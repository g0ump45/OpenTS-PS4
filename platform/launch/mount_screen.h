/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OT_MOUNT_SCREEN_H
#define OT_MOUNT_SCREEN_H
#include <stdint.h>
typedef struct {
    int selected;
    const char *destination;
    const char *roots[16];
    int attempted[17],codes[17],directory_codes[16],base_codes[3];
    int write_ok,readback,sync_result;
} OtMountResults;
void ot_mount_draw(uint32_t *pixels,int width,int height,const OtMountResults *results);
int ot_mount_present(const OtMountResults *results);
#endif
