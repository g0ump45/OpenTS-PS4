/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OT_LOGGING_H
#define OT_LOGGING_H
#ifdef __cplusplus
extern "C" {
#endif
void ot_log_init(void);
void ot_log_archive_previous(void);
void ot_log_stage(const char *stage);
const char *ot_log_path(void);
#ifdef __cplusplus
}
#endif
#endif
