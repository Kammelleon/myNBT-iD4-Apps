// SPDX-License-Identifier: GPL-3.0-only
// the display models installed with this page
#ifndef APPS_BOOST_AND_TORQUE_STYLE_HPP
#define APPS_BOOST_AND_TORQUE_STYLE_HPP
#if defined STYLE_GAUGES
#include "apps/boost-and-torque/gauges/gauges.hpp"
#elif defined STYLE_BARS
#include "apps/boost-and-torque/bars/bars.hpp"
#elif defined STYLE_CLASSIC
#include "apps/boost-and-torque/classic/classic.hpp"
#else
#include "apps/boost-and-torque/basic/basic.hpp"
#endif
#endif
