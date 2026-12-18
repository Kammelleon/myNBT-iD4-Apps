// SPDX-License-Identifier: GPL-3.0-only
// host test of the overview of the Fault codes screen: each unit, its messages and the wait
#include "apps/fault-codes/page/test_visit.hpp"

static void readingThenTheUnitsAnswerOneByOne() {
    Visit v;
    assert(overview(v.ids) && title(v.ids) == "Reading the fault memory");
    for (unsigned i = 0; i < unit_count; ++i) assert(row(v.ids, i) == status_reading);
    write(record, "T2 10100\nU 12 A\n12 000059 09\n");
    v.tick(700);
    v.tick(600);
    assert(row(v.ids, 0) == status_faults && row(v.ids, 1) == status_reading && row(v.ids, 2) == status_reading);
    assert(title(v.ids) == "Reading the fault memory");
    // a press already opens what has come in
    v.screen.press(0);
    v.tick(100);
    assert(!overview(v.ids) && glyph(v.ids, index_model) == 1 && glyph(v.ids, total_model) == 1);
}

static void everyUnitAnswered() {
    Visit v;
    write(record, "T2 10100\nU 12 A\nU 18 A\nU 29 A\n12 000059 09\n18 005016 20\n29 480B77 01\n29 480B78 01\n");
    v.tick(700);
    v.tick(600);
    assert(overview(v.ids) && row(v.ids, 0) == status_faults && row(v.ids, 1) == status_faults);
    assert(row(v.ids, 2) == status_faults + 1);
    assert(title(v.ids) == "Turn the knob to choose a unit");
    assert(glyph(v.ids, index_model) == glyph_blank);
}

static void noFaultsNoAnswerAndAMixOfBoth() {
    Visit none;
    write(record, "T2 10100\nU 12 A\nU 18 A\nU 29 A\n");
    none.tick(700);
    none.tick(600);
    assert(title(none.ids) == "No faults stored");
    for (unsigned i = 0; i < unit_count; ++i) assert(row(none.ids, i) == status_clear);
    none.screen.press(1);
    none.tick(100);
    assert(overview(none.ids) && title(none.ids) == "No faults stored");

    Visit silent;
    write(record, "T2 10100\nU 12 N\nU 18 N\nU 29 N\n");
    silent.tick(700);
    silent.tick(600);
    assert(title(silent.ids) == "No answer from the control units" && row(silent.ids, 1) == status_silent);

    Visit some;
    write(record, "T2 10100\nU 12 N\nU 18 A\nU 29 A\n");
    some.tick(700);
    some.tick(600);
    assert(title(some.ids) == "No faults in units that answered");
    assert(row(some.ids, 0) == status_silent && row(some.ids, 1) == status_clear);

    Visit faulty;
    write(record, "T2 10100\nU 12 N\nU 18 A\nU 29 A\n29 480B77 01\n");
    faulty.tick(700);
    faulty.tick(600);
    assert(title(faulty.ids) == "Turn the knob to choose a unit" && row(faulty.ids, 0) == status_silent);
}

static void noRecordMeansNoAnswerAfterTheWait() {
    Visit v;
    v.tick(25000);
    assert(title(v.ids) == "Reading the fault memory" && row(v.ids, 0) == status_reading);
    v.tick(5000);
    assert(title(v.ids) == "No answer from the control units");
    for (unsigned i = 0; i < unit_count; ++i) assert(row(v.ids, i) == status_silent);
    // an answer that comes late still counts
    write(record, "T2 99000\nU 12 A\nU 18 A\nU 29 A\n12 000059 09\n");
    v.tick(700);
    v.tick(600);
    assert(row(v.ids, 0) == status_faults && row(v.ids, 1) == status_clear);
    // a unit the reader did not reach is silent once the wait is over
    write(record, "T2 99100\nU 12 A\n");
    v.tick(600);
    assert(row(v.ids, 1) == status_silent && title(v.ids) == "No faults in units that answered");
}

static void aRecordOfAnEarlierVisitIsIgnored() {
    write(record, "T2 1000\nU 12 A\nU 18 A\nU 29 A\n12 000059 09\n");
    sport_page::FaultCodes screen(record, texts);
    unsigned ids[80];
    SportData data = SportData();
    screen.enter();
    screen.expire(50000);
    screen.expire(50600);
    screen.select(data, ids);
    assert(title(ids) == "Reading the fault memory" && row(ids, 0) == status_reading);
}

int main() {
    files();
    readingThenTheUnitsAnswerOneByOne();
    everyUnitAnswered();
    noFaultsNoAnswerAndAMixOfBoth();
    noRecordMeansNoAnswerAfterTheWait();
    aRecordOfAnEarlierVisitIsIgnored();
    remove_files();
    puts("fault overview: ok");
    return 0;
}
