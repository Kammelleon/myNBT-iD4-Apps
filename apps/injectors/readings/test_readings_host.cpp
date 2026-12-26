// SPDX-License-Identifier: GPL-3.0-only
// the installed channels, their ranges, ages and limits, and what the page shows of them
#include "apps/injectors/classic/classic.hpp"
#include <assert.h>
#include <stdio.h>

using namespace injectors;

static const char table_text[] = "12 5591 2 0.003052 1 -100 0 list\n12 5592 2 0.003052 1 -100 0 list\n"
    "12 5593 2 0.003052 1 -100 0 list\n12 5594 2 0.003052 1 -100 0 list\n12 5595 2 0.003052 1 -100 0 list\n"
    "12 5596 2 0.003052 1 -100 0 list\n12 428D 2 0.00025 1 6 0 list\n12 5956 1 1 1 0 0 list\n"
    "12 4023 1 1 1 0 0 at=17\n";

static sport::ChannelScale table[channels];

static unsigned correctionRaw(double mg) { return unsigned((mg + 100) / 0.003052 + 0.5); }

static Car car(int rpm, int kmh, int coolant) {
    const Car c = {{rpm, true}, {kmh, true}, {coolant, true}};
    return c;
}

static Readings filled(const double (&mg)[cylinders]) {
    Readings r;
    for (unsigned i = 0; i < cylinders; ++i) assert(r.reply(i, table[i], correctionRaw(mg[i]), 1000));
    assert(r.reply(battery, table[battery], 32400, 1000) && r.reply(charge, table[charge], 86, 1000));
    assert(r.reply(fitted, table[fitted], 6, 1000));
    return r;
}

static void shownValues() {
    const double mg[] = {0.34, -0.82, 1.18, -1.36, 0.64, -0.45};
    Readings r = filled(mg);
    const View v = r.view(car(820, 0, 88));
    const int numbers[] = {34, -82, 118, -136, 64, -45};
    for (unsigned i = 0; i < cylinders; ++i)
        assert(v.correction[i].valid && v.correction[i].number == numbers[i] && !v.beyond[i]);
    assert(v.battery.number == 1410 && v.charge.number == 86 && v.state == View::empty);
    sport_page::Models set;
    set.select(v);
    assert(!strcmp(set.texts[0], "0.34") && !strcmp(set.texts[3], "-1.36") && !strcmp(set.texts[24], "14.10"));
    assert(!strcmp(set.texts[25], "86") && !strcmp(set.texts[26], "820") && !strcmp(set.texts[27], "88"));
    assert(set.at(31) == 55061 + 3 && set.at(34) == 55061 - 14 && set.at(40) == 63533);
}

static void limits() {
    const double mg[] = {4.0, 4.02, -5.0, -5.42, 2.46, 9.9};
    Readings r = filled(mg);
    const View v = r.view(car(820, 0, 88));
    const bool beyond[] = {false, true, false, true, false, true};
    for (unsigned i = 0; i < cylinders; ++i) assert(v.beyond[i] == beyond[i]);
    assert(v.state == View::noticeable);
    sport_page::Models set;
    set.select(v);
    assert(!*set.texts[3] && !strcmp(set.texts[9], "-5.42") && set.at(34) == 55122 + 60 - 54);
    assert(set.at(36) == 55242 && !strcmp(set.texts[32], "Check injector"));
    // no verdict while driving, revving or without the car's speed
    const Car cars[] = {car(820, 7, 88), car(1500, 0, 88), {{820, true}, {0, false}, {88, true}}};
    for (unsigned c = 0; c < 3; ++c)
        for (unsigned i = 0; i < cylinders; ++i) assert(!r.view(cars[c]).beyond[i]);
    assert(r.view(cars[0]).state == View::revving && r.view(cars[1]).state == View::revving);
    assert(r.view(car(820, 0, 40)).state == View::cold && r.view(car(820, 0, 40)).beyond[1]);
    const View off = r.view(car(0, 0, 88));
    assert(off.state == View::standing && !off.correction[1].valid && off.battery.valid && off.charge.valid);
}

static void ages() {
    const double mg[] = {0, 0, 0, 0, 0, 0};
    Readings r = filled(mg);
    assert(Readings().wanted(5) == 0x1FF && r.wanted(2000) == 0x7F && r.wanted(61000) == 0x17F);
    // the ends of the range are no readings, nor is a charge over 100 %
    assert(!r.reply(0, table[0], 0, 2000) && !r.reply(1, table[1], 65535, 2000));
    assert(!r.reply(charge, table[charge], 255, 2000));
    assert(!r.view(car(820, 0, 88)).correction[0].valid && !r.view(car(820, 0, 88)).charge.valid);
    assert(r.reply(charge, table[charge], 86, 2000));
    r.expire(60000);
    assert(r.view(car(820, 0, 88)).charge.valid && !r.view(car(820, 0, 88)).battery.valid);
    r.expire(400000);
    assert(r.view(car(820, 0, 88)).state == View::waiting);
    r.refuse(charge);
    assert(r.wanted(400000) == 0x7F);
}

int main() {
    assert(sport::parseChannels(table_text, table, channels) && table[charge].place == 18 && !table[battery].place);
    shownValues();
    limits();
    ages();
    puts("Injector readings verified");
}
