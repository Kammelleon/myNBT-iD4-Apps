// SPDX-License-Identifier: GPL-3.0-only
// trip CDS fields, invalidation, rolling rates and installed image selection
#include "apps/trip-and-fuel/page/trip.hpp"
#include <assert.h>

using namespace trip;

static const char* const messages[] = {
    "{\"consumption\":65535}",
    "{\"fuel\":{\"range\":833,\"tanklevel\":46,\"reserve\":0}}",
    "{\"averageConsumption\":{\"averageConsumption1\":6.7,\"averageConsumption2\":10.8,\"unit\":1}}",
    "{\"averageSpeed\":{\"averageSpeed1\":88.8,\"averageSpeed2\":63.5,\"unit\":1}}",
    "{\"odometer\":187420}", "{\"temperatureExterior\":2.5}", "{\"battery\":82}", "{\"temperatureInterior\":21.5}"
};

static void readings() {
    Values v = Values();
    for (unsigned i = 0; i < 8; ++i) v.deliver(i, messages[i], 100);
    v.expire(5099);
    assert(v.range.value == 833 && v.tank.value == 46 && v.reserve.stamp && !v.reserve.value);
    assert(v.consumption10.value == 108 && v.kmh10.value == 635 && v.odometer.value == 187420);
    assert(v.exterior10.value == 25 && v.percent.value == 82 && v.interior10.value == 215);
    v.expire(5100);
    assert(!v.range.stamp && !v.tank.stamp && !v.reserve.stamp && !v.consumption10.stamp);
    assert(!v.kmh10.stamp && !v.odometer.stamp && !v.exterior10.stamp && !v.percent.stamp && !v.interior10.stamp);
}

static void rejected() {
    const char* const bad[] = {
        "{\"consumption\":65536}", "{\"fuel\":{\"range\":3001,\"tanklevel\":151,\"reserve\":2}}",
        "{\"averageConsumption\":{\"averageConsumption2\":100,\"unit\":1}}",
        "{\"averageSpeed\":{\"averageSpeed2\":400.1,\"unit\":1}}", "{\"odometer\":1000000}",
        "{\"temperatureExterior\":-60.1}", "{\"battery\":255}", "{\"temperatureInterior\":90.1}"
    };
    Values v = Values();
    for (unsigned i = 0; i < 8; ++i) {
        v.deliver(i, messages[i], 100);
        v.deliver(i, bad[i], 200);
    }
    assert(!v.counter.count && !v.range.stamp && !v.tank.stamp && !v.reserve.stamp);
    assert(!v.consumption10.stamp && !v.kmh10.stamp && !v.odometer.stamp);
    assert(!v.exterior10.stamp && !v.percent.stamp && !v.interior10.stamp);
    v.deliver(average, "{\"averageConsumption\":{\"averageConsumption2\":8.2,\"unit\":0}}", 300);
    v.deliver(speed, "{\"averageSpeed\":{\"averageSpeed2\":15,\"unit\":2}}", 300);
    assert(!v.consumption10.stamp && !v.kmh10.stamp);
    v.deliver(fuel, "{\"fuel\":{\"range\":42,\"tanklevel\":5.5,\"reserve\":1}}", 300);
    assert(v.range.value == 42 && !v.tank.stamp && v.reserve.value);
}

static void rate() {
    Counter c = Counter();
    SportData d = SportData();
    d.kmh = 90;
    d.valid = SPORT_KMH;
    c.push(messages[0], 1000);
    c.push("{\"consumption\":2349}", 2000);
    assert(c.tenths(d) == -1);
    c.push("{\"consumption\":4699}", 3000);
    assert(c.tenths(d) == 94);
    d.kmh = 4;
    assert(c.tenths(d) == 85);
    d.kmh = 5;
    assert(c.tenths(d) == 1692);
    d.valid = 0;
    assert(c.tenths(d) == -1);
    d.valid = SPORT_KMH;
    for (int i = 4; i <= 9; ++i) c.push("{\"consumption\":4699}", 1000*i);
    c.expire(10500);
    assert(c.count == 6 && !c.tenths(d));
    c.expire(10501);
    assert(c.tenths(d) == -1);
    c.push(messages[0], 12000);
    c.push(messages[0], 15000);
    assert(c.count == 1);
    c.push(0, 16000);
    assert(!c.count);
}


static void images() {
    sport_page::Trip screen;
    unsigned empty[64], ids[64];
    screen.blank(empty);
    assert(screen.first() == 32 && screen.count() == 39 && screen.readings() == SPORT_KMH);
    assert(empty[0] == 55011 && empty[7] == 55011 && empty[11] == 55103 && empty[16] == 55034);
    assert(empty[19] == 55034 && empty[22] == 55034 && empty[28] == 55057 && empty[32] == 55057);
    assert(empty[35] == 55057 && empty[6] == 55154 && empty[15] == 55113);
    SportData d = SportData();
    d.valid = SPORT_KMH;
    d.kmh = 90;
    for (unsigned i = 0; i < 8; ++i) {
        assert(screen.feed(i)->log_text);
        screen.deliver(i, messages[i], 1000);
    }
    assert(!screen.feed(8));
    screen.deliver(consumption, "{\"consumption\":2349}", 2000);
    screen.deliver(consumption, "{\"consumption\":4699}", 3000);
    screen.select(d, ids);
    assert(ids[0] == 55010 && ids[3] == 55017 && ids[4] == 55108 && ids[5] == 55106);
    assert(ids[6] == 55154+190+19 && ids[7] == 55004 && ids[9] == 55009);
    assert(ids[11] == 55099 && ids[12] == 55097 && ids[15] == 55136);
    assert(ids[16] == 55024 && ids[18] == 55044 && ids[19] == 55028 && ids[20] == 55030);
    assert(ids[22] == 55024 && ids[27] == 55025 && ids[28] == 55072 && ids[31] == 55087);
    assert(ids[32] == 55049 && ids[33] == 55055 && ids[35] == 55048 && ids[38] == 55064);
    screen.deliver(fuel, "{\"fuel\":{\"reserve\":1,\"tanklevel\":6}}", 3100);
    screen.deliver(outside, "{\"temperatureExterior\":-0.5}", 3100);
    d.kmh = 30;
    screen.select(d, ids);
    assert(ids[5] == 55107 && ids[6] == 55154+820+22 && ids[7] == 55011);
    assert(ids[11] == 55104 && ids[14] == 55112 && ids[15] == 55116);
    assert(ids[28] == 55070 && ids[29] == 55080);
    d.kmh = 0;
    screen.select(d, ids);
    assert(ids[4] == 55109 && ids[5] == 55105 && ids[6] == 55154+153);
    screen.enter();
    screen.select(SportData(), ids);
    assert(!memcmp(ids, empty, screen.count()*sizeof(unsigned)));
}

static void speedAge() {
    sport_page::Sample fields[5] = {};
    Counter counter = Counter();
    counter.push(messages[0], 1000);
    counter.push("{\"consumption\":2349}", 2000);
    counter.push("{\"consumption\":4699}", 3000);
    assert(sport_page::cds::accept(sport_page::speed, "{\"speedActual\":90}", fields, 1000));
    assert(counter.tenths(sport_page::display(fields, 3199)) == 94);
    assert(counter.tenths(sport_page::display(fields, 3200)) == -1);
    assert(sport_page::cds::accept(sport_page::speed, "{\"speedActual\":401}", fields, 3200));
    assert(counter.tenths(sport_page::display(fields, 3200)) == -1);
    assert(!sport_page::dme_fallback);
}

int main() {
    speedAge();
    readings();
    rejected();
    rate();
    images();
    puts("Trip and Fuel passed");
}
