/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OT_RAW_SCREEN_H
#define OT_RAW_SCREEN_H
#include <stdint.h>
#include "access_raw.h"
typedef struct {
    OtRawAccessResult access;
    int selected;
    const char *destination;
    const char *roots[16];
    int attempted[17],codes[17],directory_codes[16],base_codes[3];
    int write_ok,readback,sync_result;
} OtRawResults;
void ot_raw_draw(uint32_t *pixels,int width,int height,const OtRawResults *results);
int ot_raw_present(const OtRawResults *results);
#endif
