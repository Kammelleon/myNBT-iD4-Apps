// SPDX-License-Identifier: GPL-3.0-only
// whether the driver is to be told of a regeneration, from readings of the diesel engine control unit
#ifndef APPS_PARTICULATE_FILTER_NOTIFY_DETECTOR_HPP
#define APPS_PARTICULATE_FILTER_NOTIFY_DETECTOR_HPP
#include <stdint.h>

namespace regeneration_notice {

enum Answer { unread, refused, no, yes };

struct Reading {
    Answer running, requested;
    bool temperature_known;
    int temperature_c;  // before the filter
};

class Detector {
public:
    enum { apart_ms = 1500, quiet_ms = 60000, stood_ms = 300000, hot_c = 500, gap_ms = 90000 };

    Detector() : told_(false), since_(0), quiet_since_(0), quiet_last_(0), stopped_(0) {}

    bool told() const { return told_; }
    void newLook() { since_ = 0; }

    // true once per regeneration
    bool read(const Reading& r, uint64_t ms) {
        if (r.running == unread || r.requested == unread) return false;
        const bool fallback = r.running == refused;
        const bool burns = fallback ? r.requested == yes && r.temperature_known && r.temperature_c >= hot_c :
                                      r.running == yes;
        const bool quiet = r.requested != yes && (r.running == no || (fallback && r.requested == no));
        if (!burns) since_ = 0;
        if (quiet) return calm(ms);
        quiet_since_ = 0;
        if (!burns) return false;
        if (!since_) since_ = ms;
        if (told_ || ms - since_ < apart_ms) return false;
        told_ = true;
        return true;
    }

    void engine(bool running, uint64_t ms) {
        if (!running) {
            if (!stopped_) stopped_ = ms;
            return;
        }
        if (stopped_ && ms - stopped_ >= stood_ms) {
            told_ = false;
            since_ = quiet_since_ = 0;
        }
        stopped_ = 0;
    }

private:
    bool calm(uint64_t ms) {
        if (!quiet_since_ || ms - quiet_last_ > gap_ms) quiet_since_ = ms;
        quiet_last_ = ms;
        if (ms - quiet_since_ >= quiet_ms) told_ = false;
        return false;
    }

    bool told_;
    uint64_t since_, quiet_since_, quiet_last_, stopped_;
};
}
#endif
