/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <cstdint>
#include <string>
namespace otsetup {
// Keep these short enough for the setup screen's three status lines. Unknown
// codes must remain unknown rather than presenting a guessed diagnosis.
inline const char* download_error_help(uint32_t code){
 switch(code){
 case 0x8095f00b: return "Server certificate name does not match. Check network/DNS; if it persists, send the USB log.";
 case 0x8095f00c: return "Server certificate issuer is not trusted. Check PS4 date/time; if correct, send the USB log.";
 case 0x8095f00d: return "Certificate has expired, or PS4 clock is ahead. Set the correct date/year/time in Settings > Date and Time; retry.";
 case 0x8095f00e: return "Certificate is not valid yet; PS4 clock may be behind. Set the correct date/year/time in Settings > Date and Time; retry.";
 case 0x8095f010: return "Server rejected the secure connection. Retry later; if it persists, send the USB log.";
 case 0x80431068: return "Connection timed out. Check the PS4 network connection and retry; partial downloads are kept.";
 case 0x80431063: return "Network communication failed. Check the PS4 network connection and retry; partial downloads are kept.";
 case 0x80431022: return "Download service ran out of memory. Close and reopen OpenTS, then retry.";
 }
 if((code>=0x80436001&&code<=0x8043600a)||(code>=0x804101dc&&code<=0x804101ef))
  return "Download server address lookup failed. Check the PS4 network/DNS settings, then retry.";
 if((code&0xffff0000)==0x80950000||code==0x80431075)
  return "Secure connection failed. Check PS4 date/time and network; if correct, send the USB log.";
 return "Unrecognized download-service error. Retry; if it persists, send the USB log with this code.";
}
inline std::string download_status_help(int status){
 std::string reason;
 if(status==403)reason="Server refused access. Retry later; if it persists, send the USB log.";
 else if(status==404||status==410)reason="Download file is no longer at this address. Send the USB log so the download link can be updated.";
 else if(status==429)reason="Server is limiting downloads. Wait a few minutes, then retry.";
 else if(status>=500&&status<=599)reason="Download server has a temporary problem. Retry later; partial downloads are kept.";
 else reason="Unexpected server response. Retry; if it persists, send the USB log.";
 return "Download server returned HTTP "+std::to_string(status)+" - "+reason;
}
}
