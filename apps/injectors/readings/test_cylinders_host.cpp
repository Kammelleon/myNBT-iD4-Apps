// SPDX-License-Identifier: GPL-3.0-only
// engines with four and six cylinders: what is asked, where the bars stand and what counts as a reading
#include "apps/injectors/classic/classic.hpp"
#include <assert.h>
#include <stdio.h>

using namespace injectors;

static sport::ChannelScale scaleOf(double mul, double add) {
    sport::ChannelScale s;
    s.bytes = 2;
    s.mul = mul;
    s.add = add;
    s.present = true;
    return s;
}

static const sport::ChannelScale plain = scaleOf(1, 0), amount = scaleOf(0.003052, -100);
static const Car idling = {{820, true}, {0, true}, {88, true}};

static void correct(Readings& r, unsigned i, double mg, uint64_t ms) {
    assert(r.reply(i, amount, unsigned((mg + 100) / 0.003052 + 0.5), ms));
}

static void four() {
    Readings r;
    assert(r.wanted(5) == 0x1FF && r.view(idling).fitted == 6);
    assert(r.reply(fitted, plain, 4, 1000) && r.wanted(1500) == 0x14F);
    const double mg[] = {0.34, -0.82, 4.4, -1.36};
    for (unsigned i = 0; i < 4; ++i) correct(r, i, mg[i], 1000);
    // what an unused place answers is neither shown nor judged
    correct(r, 5, 9.9, 1000);
    const View v = r.view(idling);
    assert(v.fitted == 4 && v.beyond[2] && !v.beyond[5] && v.state == View::noticeable);
    sport_page::Models set;
    set.select(v);
    const char* const names[] = {"", "1", "2", "3", "4", ""};
    const char* const white[] = {"", "0.34", "-0.82", "", "-1.36", ""};
    for (unsigned i = 0; i < cylinders; ++i) {
        assert(!strcmp(set.texts[12 + i], names[i]) && !strcmp(set.texts[i], white[i]));
        assert((set.at(31 + i) == 55243) == !*names[i]);
        assert(!strcmp(set.texts[6 + i], i == 3 ? "4.40" : ""));
    }
    r.reset();
    assert(r.view(idling).fitted == 4 && r.wanted(5) == 0x14F && r.view(idling).state == View::waiting);
}

static void six() {
    Readings r;
    assert(r.reply(fitted, plain, 6, 1000) && r.wanted(1500) == 0x17F && r.view(idling).fitted == 6);
    assert(r.view(idling).state == View::waiting);
    sport_page::Models set;
    set.select(r.view(idling));
    for (unsigned i = 0; i < cylinders; ++i) assert(set.at(31 + i) == 55000 && set.texts[12 + i][0] == char('1' + i));
}

// without a usable number the page keeps all six places
static void unknown() {
    const unsigned bad[] = {0, 2, 7, 255};
    for (unsigned i = 0; i < 4; ++i) {
        Readings r;
        assert(!r.reply(fitted, plain, bad[i], 1000) && r.view(idling).fitted == 6 && r.wanted(1500) == 0x1FF);
        r.refuse(fitted);
        assert(r.wanted(1500) == 0x17F);
    }
    sport_page::Models set;
    set.select(View());
    assert(set.at(31) == 55000 && set.at(36) == 55000);
}

int main() {
    four();
    six();
    unknown();
    puts("Injector places verified");
}
