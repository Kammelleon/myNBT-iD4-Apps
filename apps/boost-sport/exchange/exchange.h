// SPDX-License-Identifier: GPL-3.0-only
// a single expiring request and the newest complete frame
#ifndef APPS_BOOST_SPORT_EXCHANGE_EXCHANGE_H
#define APPS_BOOST_SPORT_EXCHANGE_EXCHANGE_H

#include "apps/boost-sport/metrics/metrics.h"
#include "apps/boost-sport/ram_files.h"
#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

#define SPORT_DID_VERSION "S2 "

#ifndef SPORT_HOME
#define SPORT_HOME "/var/opt/hmi/data/rw/Plugins/BoostSport"
#endif

#include "platform/picture/picture.hpp"

struct Request {
    uint64_t stamp;
    unsigned owner, generation;
    SportData data;
};
#endif
