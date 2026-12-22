// SPDX-License-Identifier: GPL-3.0-only
// image models for the style selected at build time
#ifndef APPS_G_FORCE_STYLE_HPP
#define APPS_G_FORCE_STYLE_HPP
#if defined STYLE_GAUGES
#include "apps/g-force/gauges/gauges.hpp"
#elif defined STYLE_CLASSIC
#include "apps/g-force/classic/classic.hpp"
#else
#include "apps/g-force/basic/basic.hpp"
#endif
#endif
