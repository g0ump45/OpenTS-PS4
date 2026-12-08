/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#if __has_include(<source_location>)
#include <source_location>
using OpenTSSourceLocation = std::source_location;
#else
// OpenOrbis's bundled libc++ predates source_location. Clang's call-site
// builtins retain the same file/line diagnostics without changing save data.
class OpenTSSourceLocation {
    char const *File;
    unsigned Line;
public:
    static constexpr OpenTSSourceLocation current(char const *file=__builtin_FILE(), unsigned line=__builtin_LINE()) noexcept { return {file,line}; }
    constexpr OpenTSSourceLocation(char const *file, unsigned line) noexcept : File(file), Line(line) {}
    constexpr char const *file_name() const noexcept {return File;}
    constexpr unsigned line() const noexcept {return Line;}
};
#endif
