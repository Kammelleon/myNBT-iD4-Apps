// SPDX-License-Identifier: GPL-3.0-only
// host test of the knob on the Fault codes screen: turning chooses a unit, a press opens it and shows its faults
#include "apps/fault-codes/page/test_visit.hpp"

static const char* const all = "T2 10100\nU 12 A\nU 18 A\nU 29 A\n12 000059 09\n12 000090 01\n29 480B77 01\n";

static void loaded(Visit& v, const char* text) {
    write(record, text);
    v.tick(700);
    v.tick(600);
}

static void turningLightsTheUnitUnderTheKnob() {
    Visit v;
    loaded(v, all);
    assert(lit(v.ids) == no_unit && title(v.ids) == "Turn the knob to choose a unit");
    v.screen.point(0);
    v.tick(100);
    assert(overview(v.ids) && lit(v.ids) == 0 && title(v.ids) == "Press to open, turn to change unit");
    // EGS holds no faults: it lights, and the line says what else there is
    v.screen.point(1);
    v.tick(100);
    assert(overview(v.ids) && lit(v.ids) == 1 && title(v.ids) == "Turn the knob to choose a unit");
    v.screen.point(2);
    v.tick(5000);
    assert(overview(v.ids) && lit(v.ids) == 2);
    v.screen.point(unit_count);
    v.tick(100);
    assert(lit(v.ids) == 2);
}

static void aPressOpensTheUnitAndShowsItsFaultsInTurn() {
    Visit v;
    loaded(v, all);
    v.screen.point(0);
    v.screen.press(0);
    v.tick(100);
    assert(!overview(v.ids) && glyph(v.ids, index_model) == 1 && glyph(v.ids, total_model) == 2);
    assert(title(v.ids) == "Internal DME fault" && glyph(v.ids, code_model) == 9);
    v.screen.press(0);
    v.tick(100);
    assert(glyph(v.ids, index_model) == 2 && glyph(v.ids, total_model) == 2);
    assert(title(v.ids) == "This is a long title that does not f");
    // after the last fault the overview comes back with the unit still under the knob
    v.screen.press(0);
    v.tick(100);
    assert(overview(v.ids) && lit(v.ids) == 0 && title(v.ids) == "Press to open, turn to change unit");
    v.screen.press(0);
    v.tick(100);
    assert(!overview(v.ids) && glyph(v.ids, index_model) == 1);
}

static void turningAwayFromAnOpenUnitShowsTheOverview() {
    Visit v;
    loaded(v, all);
    v.screen.press(0);
    v.tick(100);
    v.screen.point(0);
    v.tick(100);
    assert(!overview(v.ids));
    v.screen.point(2);
    v.tick(100);
    assert(overview(v.ids) && lit(v.ids) == 2);
    v.screen.press(2);
    v.tick(100);
    assert(!overview(v.ids) && glyph(v.ids, total_model) == 1 && glyph(v.ids, code_model) == 7);
}

// a press can come without the cursor ever being reported on the button
static void aPressAloneOpensItsUnit() {
    Visit v;
    loaded(v, all);
    v.screen.press(2);
    v.tick(100);
    assert(!overview(v.ids) && glyph(v.ids, total_model) == 1);
    v.screen.press(0);
    v.tick(100);
    assert(!overview(v.ids) && glyph(v.ids, total_model) == 2 && glyph(v.ids, index_model) == 1);
}

static void aUnitWithoutFaultsDoesNotOpen() {
    Visit v;
    loaded(v, "T2 10100\nU 12 A\nU 18 A\nU 29 A\n");
    v.screen.press(1);
    v.tick(100);
    assert(overview(v.ids) && lit(v.ids) == 1 && title(v.ids) == "No faults stored");
    v.screen.press(unit_count);
    v.tick(100);
    assert(overview(v.ids) && lit(v.ids) == 1);
}

static void anOpenUnitThatLosesItsFaultsShowsTheOverview() {
    Visit v;
    loaded(v, all);
    v.screen.press(0);
    v.screen.press(0);
    v.tick(100);
    assert(!overview(v.ids) && glyph(v.ids, index_model) == 2);
    write(record, "T2 10200\nU 12 A\nU 18 A\nU 29 A\n12 000059 09\n29 480B77 01\n");
    v.tick(700);
    assert(overview(v.ids) && lit(v.ids) == 0);
    write(record, "T2 10300\nU 12 A\nU 18 A\nU 29 A\n");
    v.tick(700);
    assert(overview(v.ids) && title(v.ids) == "No faults stored");
}

static void longTitlesScrollAndANewFaultRestartsThem() {
    Visit v;
    loaded(v, "T2 10100\nU 12 A\n12 000090 01\n12 000059 01\n");
    v.screen.press(0);
    v.tick(100);
    assert(title(v.ids) == "This is a long title that does not f");
    v.tick(2000);
    assert(letter(v.ids, 0) == 'T');
    v.tick(250);
    assert(letter(v.ids, 0) == 'h');
    v.screen.press(0);
    v.tick(100);
    assert(title(v.ids) == "Internal DME fault");
}

static void theBlankPageMatchesTheDescription() {
    sport_page::FaultCodes screen(record, texts);
    unsigned ids[80];
    screen.blank(ids);
    assert(screen.first() == 31 && screen.count() == 57 && screen.buttons() == unit_count);
    assert(overview(ids) && glyph(ids, index_model) == glyph_blank && title(ids).empty());
    assert(ids[unit_model - first_model] == names_base + unit_blank && row(ids, 0) == status_blank);
    assert(lit(ids) == no_unit);
}

int main() {
    files();
    turningLightsTheUnitUnderTheKnob();
    aPressOpensTheUnitAndShowsItsFaultsInTurn();
    turningAwayFromAnOpenUnitShowsTheOverview();
    aPressAloneOpensItsUnit();
    aUnitWithoutFaultsDoesNotOpen();
    anOpenUnitThatLosesItsFaultsShowsTheOverview();
    longTitlesScrollAndANewFaultRestartsThem();
    theBlankPageMatchesTheDescription();
    remove_files();
    puts("fault view: ok");
    return 0;
}
