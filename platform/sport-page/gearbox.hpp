// SPDX-License-Identifier: GPL-3.0-only
// whether the car has a manual gearbox, from the engine.info vehicle property
#ifndef PLATFORM_SPORT_PAGE_GEARBOX_HPP
#define PLATFORM_SPORT_PAGE_GEARBOX_HPP
#include "platform/sport-page/screen.hpp"
#include "platform/sport-page/value.hpp"

namespace sport_page {
// Unknown counts as an automatic everywhere: only a car that says it is a manual is treated as one.
class Gearbox {
public:
    enum Type { unknown, manual, automatic };

    Gearbox() : told_(unknown), answered_(false) {}
    Type type() const { return answered_ ? automatic : told_; }
    bool isManual() const { return type() == manual; }
    const char* name() const { return type() == manual ? "manual" : type() == automatic ? "automatic" : "unknown"; }

    static const Feed& feed() {
        static const Feed spec = {"engine.info", 1000, 10000, true};
        return spec;
    }

    // gearboxType: 0 manual, 1 to 4 kinds of automatic, 15 not known yet. A record without a number of gears is not
    // filled in, so its zero says nothing. What says nothing leaves the type as it was.
    void deliver(const char* text) {
        int64_t type, gears;
        if (!cds::thousandths(text, "info", "gearboxType", type) ||
            !cds::thousandths(text, "info", "numberOfGears", gears)) return;
        if (type == 0 && gears >= 4000 && gears <= 8000) told_ = manual;
        if (type >= 1000 && type <= 4000) told_ = automatic;
    }

    // a control unit of an automatic gearbox gave a valid answer, which no manual car can do
    void unitAnswered() { answered_ = true; }

private:
    Type told_;
    bool answered_;
};
}
#endif
