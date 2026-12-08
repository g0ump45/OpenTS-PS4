/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OPENTS_PS4_PLATFORM_H
#define OPENTS_PS4_PLATFORM_H
typedef struct { int x, y, w, h; } OT_Rect;
OT_Rect ot_fit(int output_w, int output_h, int logical_w, int logical_h);
/* bit 0 tibsun.mix, bit 1 local.mix; hints, not archive validation. */
unsigned ot_data_probe(const char *root);
int ot_sony_ds4(unsigned vendor, unsigned product);
#endif
