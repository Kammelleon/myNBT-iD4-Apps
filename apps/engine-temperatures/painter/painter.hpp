// SPDX-License-Identifier: GPL-3.0-only
// render one transparent temperature PNG
#ifndef ENGINE_TEMPERATURES_PAINTER_HPP
#define ENGINE_TEMPERATURES_PAINTER_HPP
#include "apps/engine-temperatures/exchange/exchange.hpp"

namespace temperatures {
int drawPanel(const Panel& panel, unsigned char* png, unsigned capacity);
}
#endif
