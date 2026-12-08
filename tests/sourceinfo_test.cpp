/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "sourceinfo.h"
#include <cstdio>
constexpr unsigned expected_line=__LINE__+1;
constexpr auto location=OpenTSSourceLocation::current();
static_assert(location.line()==expected_line, "Call-site line must survive the SDK fallback");
static_assert(location.file_name()[0]!='\0', "Diagnostic source file must remain available");
int main() {std::printf("PASS source location: %s:%u\n",location.file_name(),location.line());}
