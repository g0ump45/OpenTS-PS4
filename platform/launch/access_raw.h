/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OT_ACCESS_RAW_H
#define OT_ACCESS_RAW_H
#include <stdint.h>
typedef struct {uint64_t value;uint8_t carry;} OtGhReply;
typedef struct {
    int before,after,version,version_errno,requested,result,result_errno,version_compat;
    OtGhReply version_reply,request_reply;
} OtRawAccessResult;
void ot_gh_raw(uint64_t command,void *data,OtGhReply *reply);
OtRawAccessResult ot_request_usb_access_raw(void);
#endif
