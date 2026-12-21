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
    assert(v.consumption10.value == 108 && v.kmh10.value == 635 && !v.distance.known());
    assert(v.consumption10.unit == 1 && v.kmh10.unit == 1);
    assert(v.exterior10.value == 25 && v.percent.value == 82 && v.interior10.value == 215);
    v.expire(5100);
    assert(!v.range.stamp && !v.tank.stamp && !v.reserve.stamp && !v.consumption10.stamp);
    assert(!v.kmh10.stamp && !v.exterior10.stamp && !v.percent.stamp && !v.interior10.stamp);
}

static void rejected() {
    const char* const bad[] = {
        "{\"consumption\":65536}", "{\"fuel\":{\"range\":3001,\"tanklevel\":100,\"reserve\":2}}",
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
    assert(!v.consumption10.stamp && !v.kmh10.stamp);
    assert(!v.exterior10.stamp && !v.percent.stamp && !v.interior10.stamp);
    v.deliver(average, "{\"averageConsumption\":{\"averageConsumption2\":8.2,\"unit\":0}}", 300);
    v.deliver(speed, "{\"averageSpeed\":{\"averageSpeed2\":15,\"unit\":3}}", 300);
    assert(!v.consumption10.stamp && !v.kmh10.stamp);
    v.deliver(average, "{\"averageConsumption\":{\"averageConsumption2\":27.4,\"unit\":3}}", 300);
    v.deliver(speed, "{\"averageSpeed\":{\"averageSpeed2\":15,\"unit\":2}}", 300);
    assert(v.consumption10.value == 274 && v.consumption10.unit == 3 && v.kmh10.value == 150 && v.kmh10.unit == 2);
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
    assert(screen.first() == 31 && screen.count() == 57 && screen.readings() == SPORT_KMH);
    assert(empty[25] == 55189 && empty[27] == 55211 && empty[32] == 55231 && empty[34] == 55243);
    assert(empty[37] == 55243 && empty[40] == 55243 && empty[46] == 55265 && empty[50] == 55265);
    assert(empty[53] == 55265 && empty[2] == 55004 && empty[19] == 55177 && empty[10] == 55068);
    SportData d = SportData();
    d.valid = SPORT_KMH;
    d.kmh = 90;
    for (unsigned i = 0; i < 8; ++i) {
        assert(screen.feed(i)->log_text == (strcmp(screen.feed(i)->property, "driving.odometer") != 0));
        screen.deliver(i, messages[i], 1000);
    }
    assert(!screen.feed(8));
    screen.deliver(consumption, "{\"consumption\":2349}", 2000);
    screen.deliver(consumption, "{\"consumption\":4699}", 3000);
    screen.select(d, ids);
    assert(ids[21] == 55188 && ids[22] == 55195 && ids[16] == 55116 && ids[5] == 55033);
    assert(ids[32] == 55227 && ids[33] == 55225 && ids[19] == 55177 && ids[27] == 55209 && ids[29] == 55204);
    assert(ids[13] == 55095 && ids[35] == 55233 && ids[36] == 55253 && ids[37] == 55239 && ids[38] == 55237);
    assert(ids[40] == 55243 && ids[46] == 55279 && ids[49] == 55294 && ids[17] == 55150);
    assert(ids[50] == 55257 && ids[51] == 55263 && ids[53] == 55256 && ids[56] == 55272);
    screen.deliver(fuel, "{\"fuel\":{\"reserve\":1,\"tanklevel\":6}}", 3100);
    screen.deliver(outside, "{\"temperatureExterior\":-0.5}", 3100);
    d.kmh = 30;
    screen.select(d, ids);
    assert(ids[9] == 55066 && ids[32] == 55305 && ids[33] == 55310);
    assert(ids[19] == 55178 && ids[27] == 55211 && ids[10] == 55071);
    assert(ids[46] == 55277 && ids[47] == 55287);
    d.kmh = 0;
    screen.select(d, ids);
    assert(ids[16] == 55120 && ids[5] == 55030 && ids[17] == 55123);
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
