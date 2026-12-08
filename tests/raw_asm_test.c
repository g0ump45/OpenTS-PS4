/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../platform/launch/access_raw.h"
uint64_t fake_value,fake_carry,seen_number,seen_command,seen_data;
__asm__(
".text\n.globl ot_fake_syscall\not_fake_syscall:\n"
"movq %rdi,seen_number(%rip)\nmovq %rsi,seen_command(%rip)\nmovq %rdx,seen_data(%rip)\n"
"movq fake_value(%rip),%rax\ncmpq $0,fake_carry(%rip)\nje 1f\nstc\nretq\n1: clc\nretq\n");
int main(void) {
    const uint64_t values[]={0,0x100,13,78,0xffffffffffffffffULL};
    int backup=0;
    for(int carry=0;carry<2;carry++) for(unsigned i=0;i<sizeof(values)/sizeof(values[0]);i++) {
        fake_value=values[i];fake_carry=carry;OtGhReply reply={0};
        ot_gh_raw(2,&backup,&reply);
        assert(seen_number==500&&seen_command==2&&seen_data==(uintptr_t)&backup);
        assert(reply.value==fake_value&&reply.carry==carry);
    }
    puts("PASS raw assembly: command/data routing and unchanged RAX/CF capture in ten cases");return 0;
}
