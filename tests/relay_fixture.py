#!/usr/bin/env python3
"""Loopback-only authenticated REST/WebSocket fixture; never calls the public service."""
import base64
import hashlib
import json
import socket
import ssl
import struct
import sys
import threading
import time
from collections import deque
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

lock = threading.RLock()
profiles, rooms, relays = {}, {}, {}


class Peer:
    def __init__(self, handler, seat):
        self.handler, self.seat, self.lock = handler, seat, threading.Lock()
        self.profile, self.map = None, None
        self.outgoing = deque()

    def send(self, op, payload):
        head = bytes([0x80 | op])
        head += bytes([len(payload)]) if len(payload) < 126 else b'\x7e' + struct.pack('!H', len(payload))
        with self.lock:
            self.outgoing.append(head + payload)


class Handler(BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'

    def log_message(self, *args):
        pass  # No tokens, profile keys or request headers in evidence.

    def reply(self, code, data):
        body = json.dumps(data).encode()
        self.send_response(code)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Transfer-Encoding', 'chunked')
        self.send_header('Connection', 'close')
        self.end_headers()
        self.wfile.write(('%x\r\n' % len(body)).encode() + body + b'\r\n0\r\n\r\n')
        self.close_connection = True

    def do_GET(self):
        if self.path.startswith('/relay/'):
            return self.websocket()
        with lock:
            if self.path == '/rooms':
                return self.reply(200, [v['data'] for v in rooms.values()])
            profile = profiles.get(self.path)
            if profile:
                return self.reply(200, dict(name=profile['name'], outcomes=dict(win=1),
                                           exits=dict(disconnect=0), history=profile.get('history', [])))
        self.reply(404, {})

    def do_PUT(self):
        data = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        token = self.headers.get('Authorization', '')
        with lock:
            if self.path.startswith('/profiles/'):
                old = profiles.get(self.path)
                if old and old['token'] != token:
                    return self.reply(403, {})
                profiles[self.path] = dict(token=token, name=data['name'], history=(old or {}).get('history', []))
                return self.reply(200, dict(name=data['name']))
            room = self.path.removeprefix('/rooms/')
            if room not in relays or relays[room]['token'] != token:
                return self.reply(403, {})
            rooms[self.path] = dict(token=token, data=dict(data, id=room, host='relay'))
            return self.reply(200, {})

    def do_DELETE(self):
        with lock:
            if self.path in rooms and rooms[self.path]['token'] == self.headers.get('Authorization'):
                del rooms[self.path]
                return self.reply(200, {})
        self.reply(403, {})

    def websocket(self):
        room = self.path.removeprefix('/relay/')
        token = self.headers.get('Authorization')
        host = self.headers.get('X-Relay-Role') == 'host'
        with lock:
            if host:
                if room in relays:
                    return self.reply(409, {})
                relays[room] = dict(token=token, key='Bearer ' + self.headers['X-Relay-Join-Key'], peers={})
            entry = relays.get(room)
            if not entry or (not host and token != entry['key']):
                return self.reply(403, {})
            seat = 0 if host else next((i for i in range(1, 8) if i not in entry['peers']), -1)
            if seat < 0:
                return self.reply(409, {})
            peer = Peer(self, seat)
            entry['peers'][seat] = peer
        digest = hashlib.sha1((self.headers['Sec-WebSocket-Key'] + '258EAFA5-E914-47DA-95CA-C5AB0DC85B11').encode()).digest()
        self.send_response(101)
        self.send_header('Upgrade', 'websocket')
        self.send_header('Connection', 'Upgrade')
        self.send_header('Sec-WebSocket-Accept', base64.b64encode(digest).decode())
        self.end_headers()
        peer.send(1, json.dumps(dict(seat=seat)).encode())
        # One thread owns all TLS I/O for each connection. Other handlers only
        # enqueue frames; concurrent access to an SSLSocket corrupts its state.
        self.connection.setblocking(False)
        incoming, outgoing = bytearray(), bytearray()
        try:
            while True:
                with peer.lock:
                    if not outgoing and peer.outgoing:
                        outgoing.extend(peer.outgoing.popleft())
                if outgoing:
                    try:
                        n = self.connection.send(outgoing)
                        del outgoing[:n]
                    except (ssl.SSLWantReadError, ssl.SSLWantWriteError):
                        pass
                try:
                    data = self.connection.recv(4096)
                    if not data:
                        raise EOFError()
                    incoming.extend(data)
                    if len(incoming) > 131072:
                        raise ValueError('Fixture input limit exceeded')
                except (ssl.SSLWantReadError, ssl.SSLWantWriteError):
                    pass
                if len(incoming) < 2:
                    time.sleep(.002)
                    continue
                first, second = incoming[:2]
                op, size, header = first & 15, second & 127, 2
                if not first & 128 or not second & 128 or size == 127:
                    raise ValueError('Invalid client frame')
                if size == 126:
                    if len(incoming) < 4:
                        time.sleep(.002)
                        continue
                    size, header = struct.unpack('!H', incoming[2:4])[0], 4
                if size > 16384:
                    raise ValueError('Oversized client frame')
                if len(incoming) < header + 4 + size:
                    time.sleep(.002)
                    continue
                mask = incoming[header:header+4]
                body = incoming[header+4:header+4+size]
                del incoming[:header+4+size]
                body = bytes(b ^ mask[i % 4] for i, b in enumerate(body))
                if op == 8:
                    break
                if op == 9:
                    peer.send(10, body)
                elif op == 1:
                    event = json.loads(body)
                    with lock:
                        if event['type'] == 'started':
                            profile = '/profiles/' + event.get('profile', '')
                            if profile in profiles and profiles[profile]['token'] == 'Bearer ' + event.get('profileKey', ''):
                                peer.profile, peer.map = profile, event['map']
                        elif event['type'] == 'result' and peer.profile:
                            profiles[peer.profile]['history'].append(dict(map=peer.map, outcome=event['outcome'], exit_reason=event['reason']))
                elif op == 2 and len(body) >= 3 and body[1] < 2:
                    with lock:
                        target = entry['peers'].get(body[0])
                    if target and target is not peer:
                        target.send(2, bytes([seat]) + body[1:])
        except (OSError, EOFError, ValueError) as error:
            print("Fixture connection ended: " + type(error).__name__, flush=True)
        finally:
            with lock:
                entry['peers'].pop(seat, None)
                if not entry['peers']:
                    relays.pop(room, None)
            self.close_connection = True


if __name__ == '__main__':
    server = ThreadingHTTPServer(('127.0.0.1', int(sys.argv[1])), Handler)
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.minimum_version = ssl.TLSVersion.TLSv1_2
    context.load_cert_chain(sys.argv[2], sys.argv[3])
    server.socket = context.wrap_socket(server.socket, server_side=True)
    print('READY local TLS REST/WebSocket fixture', flush=True)
    server.serve_forever()
