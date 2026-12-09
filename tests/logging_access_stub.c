/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "../platform/launch/access_raw.h"
#include <stdlib.h>
#include <stdio.h>
OtRawAccessResult ot_request_usb_access_raw(void) {
    OtRawAccessResult r={0};r.before=(int)0x80020002;r.after=15;
    r.version=0x100;r.version_reply.value=0x100;r.version_reply.carry=1;r.requested=1;
    const char *pending=getenv("OPENTS_LOG_TEST_PENDING"),*usb=getenv("OPENTS_PS4_LOG_USB0");
    if(pending&&usb&&rename(pending,usb)) {r.after=(int)0x80020002;r.result=-1;}
    return r;
}
