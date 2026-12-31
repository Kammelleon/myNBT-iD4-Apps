// SPDX-License-Identifier: GPL-3.0-only
// the Trip Cost screen: its four CDS subscriptions and the two buttons for the price
#ifndef APPS_TRIP_COST_PAGE_SCREEN_HPP
#define APPS_TRIP_COST_PAGE_SCREEN_HPP
#include "apps/trip-cost/home.h"
#include "apps/trip-cost/page/fullest.hpp"
#include "apps/trip-cost/page/models.hpp"
#include "apps/trip-cost/page/price.hpp"
#include "platform/sport-page/sport-page.hpp"
#include "platform/sport-page/styled_screen.hpp"

namespace sport_page {
class TripCost : public StyledScreen<cost::Models> {
public:
    enum { dearer, cheaper, all_presses };

    TripCost() : values_(), tank_(0), units_(units::metric_units()) {}
    unsigned readings() const { return SPORT_KMH; }
    const char* program() const { return COST_PROGRAM; }
    const Feed* feed(unsigned i) const {
        static const Feed feeds[] = {
            {"engine.consumption", 1000, 1100, true},
            {"sensors.fuel", 1000, 2000, true},
            {"driving.averageConsumption", 1000, 2000, true},
            {"driving.odometer", 1000, 2000, false}
        };
        return i < cost::routes ? feeds+i : 0;
    }
    unsigned firstPress() const { return 22; }
    unsigned presses() const { return all_presses; }
    void press(unsigned i, uint64_t now) { price_.press(i == dearer ? 1 : -1, now); }

    void enter() {
        values_ = cost::Values();
        tank_ = cost::readNumber(COST_TANK, 30, 120);
        fullest_.load(COST_FULLEST);
        price_.load(COST_PRICE);
    }
    void deliver(unsigned i, const char* text, uint64_t ms) {
        values_.deliver(i, text, ms);
        if (i == cost::fuel) fullest_.see(values_.level.stamp ? values_.level.value : 0);
    }
    void expire(uint64_t ms) {
        values_.expire(ms);
        values_.distance.poll(ms);
        values_.full = tank_ ? tank_ : fullest_.litres();
        if (price_.due(ms)) {
            const int chosen = price_.cents();
            report("price in cents", chosen, price_.keep(COST_HOME, COST_PRICE, COST_PRICE ".tmp"));
        }
        if (fullest_.due())
            report("fullest tank", fullest_.litres(), fullest_.keep(COST_HOME, COST_FULLEST, COST_FULLEST ".tmp"));
    }
    void units(const units::Choice& choice) { units_ = choice; }
    void select(const SportData& data, unsigned* ids) { render(values_, data, price_.cents(), ids); }
    void blank(unsigned* ids) { render(cost::Values(), SportData(), 0, ids); }

private:
    static void report(const char* what, int number, bool saved) {
        char line[64];
        snprintf(line, sizeof line, "%s %d %s", what, number, saved ? "saved" : "not saved");
        note(line);
    }
    void render(const cost::Values& values, const SportData& data, int cents, unsigned* ids) {
        show(cost::Models(cost::Costs(values, data, cents, units_), cents, units_), ids);
    }
    cost::Values values_;
    cost::Price price_;
    cost::Fullest fullest_;
    int tank_;  // litres chosen in the Apps Manager, or 0
    units::Choice units_;
};
}
#endif
