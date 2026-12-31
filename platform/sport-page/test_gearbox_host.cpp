// SPDX-License-Identifier: GPL-3.0-only
// which engine.info records make a car a manual, an automatic or neither
#include "platform/sport-page/gearbox.hpp"
#include <assert.h>
#include <stdio.h>

using sport_page::Gearbox;

static const char* record(int type, int gears) {
    static char text[160];
    snprintf(text, sizeof text, "{\"info\":{\"numberOfGears\":%d,\"numberOfCylinders\":4,\"fuelType\":4,"
             "\"gearboxType\":%d,\"displacement\":2000}}", gears, type);
    return text;
}

static Gearbox::Type after(const char* text) {
    Gearbox gearbox;
    gearbox.deliver(text);
    return gearbox.type();
}

static void types() {
    assert(after(record(0, 6)) == Gearbox::manual && after(record(0, 5)) == Gearbox::manual);
    for (int type = 1; type <= 4; ++type) assert(after(record(type, 8)) == Gearbox::automatic);
    // a continuous gearbox has no gears to count and is still an automatic
    assert(after(record(1, 0)) == Gearbox::automatic);
}

static void unknown() {
    assert(Gearbox().type() == Gearbox::unknown && !Gearbox().isManual());
    // what a car gives before its engine control unit has reported
    assert(after(record(15, 15)) == Gearbox::unknown);
    assert(after(record(0, 0)) == Gearbox::unknown && after(record(0, 15)) == Gearbox::unknown);
    assert(after(record(5, 6)) == Gearbox::unknown && after(record(-1, 6)) == Gearbox::unknown);
    const char* const texts[] = {NULL, "", "{}", "null", "{\"info\":null}", "{\"info\":{\"numberOfGears\":6}}",
        "{\"info\":{\"gearboxType\":0}}", "{\"info\":{\"numberOfGears\":6,\"gearboxType\":null}}",
        "{\"info\":{\"numberOfGears\":6,\"gearboxType\":0.5}}", "{\"info\":{\"numberOfGears\":6,\"gearboxType\":0}"};
    for (const char* text : texts) assert(after(text) == Gearbox::unknown);
}

static void changes() {
    Gearbox gearbox;
    gearbox.deliver(record(15, 15));
    gearbox.deliver(record(0, 6));
    assert(gearbox.isManual() && !strcmp(gearbox.name(), "manual"));
    // a record that says nothing takes nothing back
    gearbox.deliver(record(15, 15));
    gearbox.deliver(NULL);
    assert(gearbox.isManual());
    // an answer of a gearbox control unit outweighs the property for good
    gearbox.unitAnswered();
    assert(gearbox.type() == Gearbox::automatic);
    gearbox.deliver(record(0, 6));
    assert(!gearbox.isManual() && !strcmp(gearbox.name(), "automatic"));
}

int main() {
    types();
    unknown();
    changes();
    puts("gearbox types passed");
}
