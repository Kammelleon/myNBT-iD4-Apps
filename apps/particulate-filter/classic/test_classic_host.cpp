// SPDX-License-Identifier: GPL-3.0-only
// the words of the list, the state in its three colours and the filter's picture
#include "apps/particulate-filter/style.hpp"
#include <assert.h>

using namespace particulate;
using sport_page::Models;

static Value known(int number) {
    const Value v = {number, true};
    return v;
}

static void reads(const Models& set, unsigned first, const char* const* expected, unsigned count) {
    for (unsigned i = 0; i < count; ++i) assert(!strcmp(set.texts[first + i], expected[i]));
}

static View driving() {
    View v = View();
    v.state = View::idle;
    v.soot_dg = known(184);
    v.exhaust_c = known(312);
    v.since_km = known(286);
    v.average_km = known(416);
    v.drop_mbar = known(24);
    return v;
}

int main() {
    Models set;
    assert(set.start == 31 && set.count == 12 && set.text_start == 43 && set.words == 21);
    set.select(View(), units::metric_units());
    const char* const empty[] = {"Soot (calc.)", "Exhaust gas", "Pressure drop", "Since last", "Average", "-", "-", "-",
                                 "-", "-", "g", "\xB0" "C", "mbar", "km", "km", "", "", "", "", "", ""};
    reads(set, 0, empty, 21);
    assert(set.ids[0] == 55000 && set.ids[1] == 55001 && set.ids[6] == 55031);
    assert(set.ids[7] == 63533 && set.ids[11] == 63533);

    Models idle;
    idle.select(driving(), units::metric_units());
    const char* const values[] = {"18.4", "312", "24", "286", "416"};
    reads(idle, 5, values, 5);
    assert(!strcmp(idle.texts[20], "No regeneration") && idle.ids[1] == 55001 + 5 && idle.ids[3] == 55013 + 3);

    View v = driving();
    v.state = View::running;
    v.exhaust_c = known(612);
    v.seconds = 5999;
    v.timed = true;
    units::Choice choice = units::metric_units();
    choice.miles = choice.fahrenheit = true;
    Models hot;
    hot.select(v, choice);
    const char* const orange[] = {"18.4", "", "24", "178", "258", "g", "\xB0" "F", "mbar", "mi", "mi", "1134",
                                  "", "", "Regenerating", "> 99:59", ""};
    reads(hot, 5, orange, 16);
    assert(hot.ids[1] == 55037 + 5);

    v.state = View::locked;
    v.timed = false;
    Models locked;
    locked.select(v, choice);
    const char* const white[] = {"Regen. locked", "", "", "", ""};
    reads(locked, 16, white, 5);
    puts("Particulate filter list verified");
}
