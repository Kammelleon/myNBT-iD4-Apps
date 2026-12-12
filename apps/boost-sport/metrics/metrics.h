// SPDX-License-Identifier: GPL-3.0-only
// display units with independent validity for each field
#ifndef APPS_BOOST_SPORT_METRICS_METRICS_H
#define APPS_BOOST_SPORT_METRICS_METRICS_H
typedef struct {
    int rpm, kmh, nm, coolant, oil;
    unsigned valid;
} SportData;

enum SportValid {
    SPORT_RPM = 1u, SPORT_KMH = 2u, SPORT_NM = 4u, SPORT_COOLANT = 8u,
    SPORT_OIL = 16u, SPORT_ALL = 31u
};
#endif
