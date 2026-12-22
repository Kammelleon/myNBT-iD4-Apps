// SPDX-License-Identifier: GPL-3.0-only
// the models of the look this build has; each look defines Scales and Models
#ifndef APPS_BOOST_SPORT_STYLE_HPP
#define APPS_BOOST_SPORT_STYLE_HPP
#if defined STYLE_GAUGES
#include "apps/boost-sport/gauges/gauges.hpp"
#elif defined STYLE_BARS
#include "apps/boost-sport/bars/bars.hpp"
#elif defined STYLE_CLASSIC
#include "apps/boost-sport/classic/classic.hpp"
#else
#include "apps/boost-sport/basic/basic.hpp"
#endif
#endif
