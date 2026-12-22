// SPDX-License-Identifier: GPL-3.0-only
// image models for the style selected at build time
#ifndef APPS_TRIP_AND_FUEL_STYLE_HPP
#define APPS_TRIP_AND_FUEL_STYLE_HPP
#if defined STYLE_GAUGES
#include "apps/trip-and-fuel/gauges/gauges.hpp"
#elif defined STYLE_BARS
#include "apps/trip-and-fuel/bars/bars.hpp"
#elif defined STYLE_CLASSIC
#include "apps/trip-and-fuel/classic/classic.hpp"
#else
#include "apps/trip-and-fuel/basic/basic.hpp"
#endif
#endif
