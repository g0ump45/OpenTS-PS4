/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OT_ACCESS_SCREEN_H
#define OT_ACCESS_SCREEN_H
#include <stdint.h>
#include "access.h"
typedef struct {
    OtAccessResult access;
    int selected;
    const char *destination;
    const char *roots[16];
    int attempted[17],codes[17],directory_codes[16],base_codes[3];
    int write_ok,readback,sync_result;
} OtAccessResults;
void ot_access_draw(uint32_t *pixels,int width,int height,const OtAccessResults *results);
int ot_access_present(const OtAccessResults *results);
#endif
