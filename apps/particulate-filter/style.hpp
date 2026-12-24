// SPDX-License-Identifier: GPL-3.0-only
// image models for the installed style
#ifndef APPS_PARTICULATE_FILTER_STYLE_HPP
#define APPS_PARTICULATE_FILTER_STYLE_HPP
#if defined STYLE_GAUGES
#include "apps/particulate-filter/gauges/gauges.hpp"
#elif defined STYLE_BARS
#include "apps/particulate-filter/bars/bars.hpp"
#elif defined STYLE_CLASSIC
#include "apps/particulate-filter/classic/classic.hpp"
#else
#include "apps/particulate-filter/basic/basic.hpp"
#endif
#endif
