/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OT_DATA_SCREEN_H
#define OT_DATA_SCREEN_H
#include <stdint.h>
void ot_data_draw(uint32_t *pixels,int width,int height,const char *logpath);
void ot_missing_data_screen(const char *logpath);
#endif
