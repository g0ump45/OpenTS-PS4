/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <atomic>
#include <chrono>
#include <memory>
#include <string>
namespace ps4net {
using TlsClock = std::chrono::steady_clock;
class Tls {
    struct State;
    std::unique_ptr<State> state;
public:
    std::string Host;
    Tls();
    ~Tls();
    Tls(Tls const &) = delete;
    Tls & operator=(Tls const &) = delete;
    void Connect(std::string const &, std::atomic<bool> const * = nullptr);
    int Read(void *, int, TlsClock::time_point, std::atomic<bool> const * = nullptr);
    void Write(void const *, size_t, std::atomic<bool> const * = nullptr);
    bool Available() const;
};
}
// Narrow compatibility surface for the shared directory/WebSocket adapter.
int PS4_Relay_Random(unsigned char *, int);
unsigned char *PS4_Relay_SHA1(unsigned char const *, size_t, unsigned char *);
int PS4_Relay_Base64(unsigned char *, unsigned char const *, int);
