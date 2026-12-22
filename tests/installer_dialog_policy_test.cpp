// SPDX-License-Identifier: GPL-3.0-or-later
#include "installer_dialog_policy.h"

using installer_dialog::Context;
using installer_dialog::should_show;

constexpr bool test_policy() {
    Context c{};
    // Explorer: new console; existing console or redirected commands: silent.
    c.input_console=c.output_console=c.error_console=c.has_console=c.own_console=true;
    if(!should_show(c))return false;
    c.own_console=false;
    if(should_show(c))return false;
    c.own_console=true;
    c.output_console=false;
    if(should_show(c))return false;

    // Wine: desktop with no console, including inherited desktop log pipes.
    c={};
    c.wine=c.graphical_session=true;
    if(!should_show(c))return false;
    c.input_console=true; // stdout and stderr redirected, but stdin is a terminal
    if(should_show(c))return false;
    c.input_console=false;
    c.error_console=true;
    if(should_show(c))return false;
    c.error_console=false;
    c.output_console=true;
    if(should_show(c))return false;
    c.output_console=false;
    c.has_console=true;
    if(should_show(c))return false;
    c.has_console=false;
    c.terminal_hint=true; // fully redirected shell
    if(should_show(c))return false;
    c.terminal_hint=false;
    c.automation=true;
    if(should_show(c))return false;
    c.automation=false;
    c.disabled=true;
    if(should_show(c))return false;
    c.disabled=false;
    c.graphical_session=false; // headless
    return !should_show(c);
}

static_assert(test_policy(),"Installer dialog launch-policy regression");
int main() {return test_policy()?0:1;}
