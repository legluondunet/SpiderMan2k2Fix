// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace installer_dialog {
struct Context {
    bool wine=false;
    bool disabled=false;
    bool input_console=false;
    bool output_console=false;
    bool error_console=false;
    bool has_console=false;
    bool own_console=false;
    bool graphical_session=false;
    bool terminal_hint=false;
    bool automation=false;
};

// On Windows, a fresh console is normally owned by the Explorer-launched
// program. Wine creates no console for a Unix launch without a terminal;
// desktop launchers may still inherit redirected output or journal pipes.
constexpr bool should_show(const Context& c) {
    if(c.disabled)return false;
    if(!c.wine)return c.output_console && c.error_console && c.own_console;
    return c.graphical_session && !c.terminal_hint && !c.automation &&
           !c.input_console && !c.output_console && !c.error_console && !c.has_console;
}
}
