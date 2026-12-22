// SPDX-License-Identifier: GPL-3.0-or-later
#include "installer_dialog_policy.h"

using installer_dialog::should_show;

constexpr bool test_policy() {
    // Default, empty, zero, other values and strings longer than one
    // character must keep the dialog enabled. Only exactly "1" opts out.
    return should_show(L'\0',0) &&
           should_show(L'0',1) &&
           should_show(L'y',1) &&
           should_show(L'1',2) &&
           should_show(L'\0',4) &&
           !should_show(L'1',1);
}

static_assert(test_policy(),"Installer dialog opt-out regression");
int main() {return test_policy()?0:1;}
