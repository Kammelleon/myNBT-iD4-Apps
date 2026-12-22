// SPDX-License-Identifier: GPL-3.0-only
// image models for the installed style
#ifndef APPS_TUNING_HEALTH_STYLE_HPP
#define APPS_TUNING_HEALTH_STYLE_HPP
#if defined STYLE_GAUGES
#include "apps/tuning-health/gauges/gauges.hpp"
#elif defined STYLE_BARS
#include "apps/tuning-health/bars/bars.hpp"
#elif defined STYLE_CLASSIC
#include "apps/tuning-health/classic/classic.hpp"
#else
#include "apps/tuning-health/basic/basic.hpp"
#endif
#endif
