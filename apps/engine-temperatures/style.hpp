// SPDX-License-Identifier: GPL-3.0-only
// image models for the installed style
#ifndef APPS_ENGINE_TEMPERATURES_STYLE_HPP
#define APPS_ENGINE_TEMPERATURES_STYLE_HPP
#if defined STYLE_GAUGES
#include "apps/engine-temperatures/gauges/gauges.hpp"
#elif defined STYLE_BARS
#include "apps/engine-temperatures/bars/bars.hpp"
#elif defined STYLE_CLASSIC
#include "apps/engine-temperatures/classic/classic.hpp"
#else
#include "apps/engine-temperatures/basic/basic.hpp"
#endif
#endif
