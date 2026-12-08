/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OT_PATH_SCREEN_H
#define OT_PATH_SCREEN_H
#include <stdint.h>
typedef struct {
    int selected;
    const char *destination;
    int attempted[5],codes[5];
    int write_ok,readback,sync_result;
} OtPathResults;
void ot_path_draw(uint32_t *pixels,int width,int height,const OtPathResults *results);
int ot_path_present(const OtPathResults *results);
#endif
