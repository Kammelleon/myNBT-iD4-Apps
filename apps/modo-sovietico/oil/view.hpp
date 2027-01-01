// SPDX-License-Identifier: GPL-3.0-only
// the oil pressure as the page draws it, in metric units
#ifndef APPS_MODO_SOVIETICO_OIL_VIEW_HPP
#define APPS_MODO_SOVIETICO_OIL_VIEW_HPP

namespace oil {
struct Value {
    int number;
    bool valid;
};

// hundredths of a bar above the air around; the lowest and highest since the page was opened, with a running engine
struct View {
    Value now, lowest, highest;
};
}
#endif
