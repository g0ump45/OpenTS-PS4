/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "logging.h"
#include <stdio.h>
#include <unistd.h>
int main(void) {
    ot_log_init();
    ot_log_archive_previous();
    printf("LIVE_STDOUT\n");
    fprintf(stderr,"LIVE_STDERR\n");
    ot_log_stage("WAITING_FOR_TEST");
    /* Parent checks on-disk bytes before allowing normal exit. */
    return getchar() == 'q' ? 0 : 1;
}
