/* SPDX-License-Identifier: GPL-3.0-or-later */
#define _POSIX_C_SOURCE 200809L
#include "logging.h"
#include <stdlib.h>
#include <stdio.h>
int main(void){
 ot_log_init();ot_log_stage("FIRST_FRAME_READY");
 if(getchar()!='a')return 1;
 unsetenv("OPENTS_TEST_FORBID_HISTORY");
 ot_log_archive_previous();ot_log_stage("EXPLICIT_ARCHIVE_READY");
 return getchar()=='q'?0:2;
}
