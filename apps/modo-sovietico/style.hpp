// SPDX-License-Identifier: GPL-3.0-only
// image models for the installed style
#ifndef APPS_MODO_SOVIETICO_STYLE_HPP
#define APPS_MODO_SOVIETICO_STYLE_HPP
#if defined STYLE_GAUGES
#include "apps/modo-sovietico/gauges/gauges.hpp"
#elif defined STYLE_BARS
#include "apps/modo-sovietico/bars/bars.hpp"
#elif defined STYLE_CLASSIC
#include "apps/modo-sovietico/classic/classic.hpp"
#else
#include "apps/modo-sovietico/basic/basic.hpp"
#endif
#endif
