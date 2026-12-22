// SPDX-License-Identifier: GPL-3.0-only
// image models for the style selected at build time
#ifndef APPS_ACCELERATION_TIMER_STYLE_HPP
#define APPS_ACCELERATION_TIMER_STYLE_HPP
#if defined STYLE_GAUGES
#include "apps/acceleration-timer/gauges/gauges.hpp"
#elif defined STYLE_BARS
#include "apps/acceleration-timer/bars/bars.hpp"
#elif defined STYLE_CLASSIC
#include "apps/acceleration-timer/classic/classic.hpp"
#else
#include "apps/acceleration-timer/basic/basic.hpp"
#endif
#endif
