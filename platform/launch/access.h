/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OT_ACCESS_H
#define OT_ACCESS_H
#include <stdint.h>
typedef struct {
    int before,after;
    int version,version_errno;
    int requested,result,result_errno;
} OtAccessResult;
OtAccessResult ot_request_usb_access(void);
#endif
