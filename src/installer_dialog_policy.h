// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>

namespace installer_dialog {
// The launch environment is deliberately irrelevant. Only an exact "1"
// opt-out suppresses the dialog, including in terminal and CI launches.
constexpr bool should_show(wchar_t first_char,std::size_t length) {
    return length!=1 || first_char!=L'1';
}
}
