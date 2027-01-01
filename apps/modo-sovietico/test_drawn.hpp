// SPDX-License-Identifier: GPL-3.0-only
// for the tests of the three drawn styles: the numbers read back as text, in both unit systems
#ifndef APPS_MODO_SOVIETICO_TEST_DRAWN_HPP
#define APPS_MODO_SOVIETICO_TEST_DRAWN_HPP
#include "apps/modo-sovietico/test_readings.hpp"
#include <assert.h>
#include <stdio.h>
#include <string>

namespace sport_page {
struct Shown {
    Models set;
    explicit Shown(const Readings& r, bool imperial = false) { set.select(r, test::choice(imperial)); }
    unsigned at(unsigned model) const { return set.ids[model - Models::start]; }

    // both images of a number in the order in which art/compact.py draws them
    std::string number(unsigned model, unsigned base) const {
        const unsigned last = at(model) - base, before = at(model + 1) - base;
        const char digits[] = {char('0' + last / 10 % 10), char('0' + last % 10), 0};
        char front[16] = "";
        const char* const signs[] = {"", "-", "n"};
        if (before >= 123 && before < 126) snprintf(front, sizeof front, "%s", signs[before - 123]);
        else if (before < 146) snprintf(front, sizeof front, "%s%u.", before < 136 ? "" : "-", (before - 126) % 10);
        else if (before < 156) snprintf(front, sizeof front, "-%u", before - 146);
        else if (base == Models::large || before < 187) snprintf(front, sizeof front, "%u", before - 156);
        else if (before == 197) snprintf(front, sizeof front, "+");
        else if (before < 208) snprintf(front, sizeof front, "+%u.", before - 198);
        else snprintf(front, sizeof front, "+%u", before - 208);
        std::string back = digits;
        if (last == 121) back = "-";
        else if (last == 122) back = "/a";
        else if (last >= 187) back = std::string("+") + char('0' + last - 187);
        else if (last >= 110) back = std::string("-") + digits[1];
        else if (last >= 100) back = digits + 1;
        return front + back;
    }

    std::string pressure(unsigned i) const {
        const unsigned model = 42 + 2 * i, base = i ? 55130 : 55080;
        const unsigned last = at(model) - base, before = at(model + 1) - base;
        char text[16] = "-";
        if (last == 10) return before == 11 ? text : "?";
        if (before == 11) snprintf(text, sizeof text, "%u", last);
        else if (before < 28) snprintf(text, sizeof text, "%u.%u", before - 12, last);
        else snprintf(text, sizeof text, "%u%u", before - 27, last);
        return text;
    }

    unsigned lit(unsigned levels) const {
        unsigned total = 0;
        for (unsigned i = 0; i < 8; ++i) {
            const unsigned state = at(34 + i) - levels - 8 * i;
            assert(state < 8);
            total += state > 6 ? 6 : state;
        }
        return total;
    }

    // actual, target and difference of a comparison
    std::string row(unsigned i, bool red = false) const {
        const unsigned model = 48 + 8 * i;
        return number(model, 55200) + " " + number(model + 2, 55450) + " " + number(model + 4, red ? 55670 : 55450);
    }
};

inline void testMetric(unsigned levels, unsigned torque) {
    const Shown s(test::sample());
    assert(s.at(31) == 55000 && s.at(32) == 55002 && s.at(33) == 55004);
    assert(s.pressure(0) == "3.6" && s.pressure(1) == "1.8" && s.pressure(2) == "10.4" && s.lit(levels) == 22);
    assert(s.row(0) == "1.21 1.25 -0.04" && s.row(1) == "181 190 -9" && s.row(2) == "0.84 0.83 +0.01");
    assert(s.at(54) == 55922 && s.at(55) == 56044 && s.at(62) == 55933 && s.at(63) == 56076);
    assert(s.at(70) == 55911 && s.at(71) == 56010 && s.at(89) == 56211 && s.at(90) == 56213);
    assert(s.number(72, 55200) == "42" && s.number(75, 55200) == "108" && s.number(78, 55200) == "96");
    assert(s.at(74) == 56110 && s.at(77) == 56113 && s.at(80) == 56112);
    assert(s.number(81, 55200) == "4600" && s.number(84, 55200) == "118" && s.number(86, 55200) == "480");
    assert(s.at(83) == 56151 && s.at(88) == torque + 25);
}

inline void testImperial(unsigned levels) {
    Readings r = test::sample();
    r.engine.nm = -35;
    const Shown s(r, true);
    assert(s.at(31) == 55001 && s.at(32) == 55003 && s.at(33) == 55007);
    assert(s.pressure(0) == "53" && s.pressure(1) == "26" && s.pressure(2) == "150" && s.lit(levels) == 21);
    // rail pressure stays in bar, and bars and marks stand where they do in metric units
    assert(s.row(0) == "18 18 -0.58" && s.row(1) == "181 190 -9" && s.at(54) == 55922 && s.at(55) == 56044);
    assert(s.number(72, 55200) == "108" && s.number(75, 55200) == "226" && s.at(74) == 56110);
    assert(s.number(84, 55200) == "73" && s.number(86, 55200) == "-26");
}

inline void testWarnings() {
    Readings r = test::sample();
    const int values[][2] = {{HEALTH_BOOST_TARGET, 65535}, {HEALTH_RAIL, 41000}, {HEALTH_CHARGE, 240},
                             {HEALTH_LAMBDA, 4096}};
    for (unsigned i = 0; i < 4; ++i) assert(health_value(&r.health, values[i][0], values[i][1], 1000));
    const Shown s(r);
    assert(s.row(0, true) == "1.21 1.56 -0.35" && s.row(1) == "205 190 +15" && s.row(2, true) == "1.00 0.83 +0.17");
    assert(s.at(89) == 56212 && s.at(90) == 56214 && s.at(74) == 56127);
    // over a target at the top of its range nothing is known
    assert(health_value(&r.health, HEALTH_BOOST, 65000, 1001) && health_value(&r.health, HEALTH_LAMBDA, 3400, 1001));
    assert(Shown(r).at(89) == 56210);
    health_refuse(&r.health, HEALTH_RAIL);
    assert(Shown(r).row(1) == "n/a 190 n/a");
    r.engine = SportData();
    r.engine.rpm = 9000;
    r.engine.valid = SPORT_RPM;
    assert(Shown(r).number(81, 55200) == "9000" && Shown(r).at(83) == 56166 && Shown(r).number(86, 55200) == "-");
}

inline void testNumbers() {
    struct Case { int value; bool sign; const char* text; };
    const Case wholes[] = {{0, false, "0"}, {7, true, "+7"}, {-7, true, "-7"}, {-40, false, "-40"},
                           {-120, true, "-120"}, {10, true, "+10"},
                           {999, true, "+999"}, {1310, false, "1310"}, {1000, true, "-"},
                           {3100, false, "-"}};
    const Case parts[] = {{0, true, "+0.00"}, {-5, true, "-0.05"}, {999, false, "9.99"}, {1000, false, "10"},
                          {1450, true, "+15"}, {-1450, true, "-15"}, {-302, false, "-3.02"}};
    Shown s((Readings()));
    for (unsigned i = 0; i < sizeof wholes / sizeof *wholes; ++i) {
        s.set.whole(50, 55450, wholes[i].value, true, 30, wholes[i].sign);
        assert(s.number(50, 55450) == wholes[i].text);
    }
    for (unsigned i = 0; i < sizeof parts / sizeof *parts; ++i) {
        s.set.hundredths(50, 55450, parts[i].value, parts[i].sign);
        assert(s.number(50, 55450) == parts[i].text);
    }
}

inline void testDrawn(unsigned levels, unsigned torque) {
    const Shown empty((Readings()));
    assert(empty.set.start == 31 && empty.set.count == 60 && !empty.set.words && !empty.lit(levels));
    for (unsigned i = 0; i < 3; ++i) assert(empty.pressure(i) == "-" && empty.row(i) == "- - -");
    assert(empty.at(89) == 56210 && empty.at(83) == 56130 && empty.at(88) == torque);
    testMetric(levels, torque);
    testImperial(levels);
    testWarnings();
    testNumbers();
}
}
#endif
