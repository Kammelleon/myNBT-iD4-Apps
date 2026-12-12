// SPDX-License-Identifier: GPL-3.0-only
// transparent Sport image for the iDrive page
#ifndef APPS_BOOST_SPORT_PANEL_PANEL_H
#define APPS_BOOST_SPORT_PANEL_PANEL_H

#include "apps/boost-sport/metrics/metrics.h"

#ifdef __cplusplus
extern "C" {
#endif

// one producer owns the persistent canvas
int sport_scales(unsigned rpm, unsigned nm);
int sport_png(const SportData *data, unsigned char *png, unsigned capacity);

#ifdef __cplusplus
}
#endif
#endif
