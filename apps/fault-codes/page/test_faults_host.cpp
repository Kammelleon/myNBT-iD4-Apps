// SPDX-License-Identifier: GPL-3.0-only
// host test of the fault record and of the image of each cell, in the overview and for a fault
#include "apps/fault-codes/page/models.hpp"
#include "platform/sport-page/screen.hpp"
#include <assert.h>
#include <stdio.h>
#include <string.h>

using namespace fault_page;

static unsigned id(const Models& m, unsigned model) { return m.ids[model - first_model]; }
static unsigned glyph(const Models& m, unsigned model) { return id(m, model) - glyphs_base; }
static unsigned name(const Models& m) { return id(m, unit_model) - names_base; }
static char letter(const Models& m, unsigned i) { return ' ' + id(m, text_model + i) - small_base; }
static unsigned row(const Models& m, unsigned unit) { return id(m, row_status_model + unit) - status_base; }

// the code and status of the fault on show as text
static void faultText(const Models& m, char* out) {
    const char hex[] = "0123456789-.ABCDEF";
    unsigned n = 0;
    for (int i = 5; i >= 0; --i) out[n++] = hex[glyph(m, code_model + i)];
    out[n++] = ' ';
    for (int i = 1; i >= 0; --i) out[n++] = hex[glyph(m, status_model + i)];
    out[n] = 0;
}

static void faultOnShow() {
    Faults f;
    assert(f.parse("U 12 A\nU 18 A\n12 480D22 09\n18 931A04 20\n"));
    char line[32];
    Models first(f, 0, 1, 1, "Sample title", 0);
    faultText(first, line);
    assert(!strcmp(line, "480D22 09") && name(first) == 0);
    assert(id(first, first_model) == detail_full && id(first, split_model) == detail_split);
    assert(glyph(first, index_model) == 1 && glyph(first, index_model + 1) == glyph_blank);
    assert(glyph(first, total_model) == 1 && index_model + number_cells == total_model);
    for (unsigned i = 0; i < unit_count; ++i) {
        assert(id(first, row_name_model + i) == names_base + unit_blank);
        assert(row(first, i) == status_blank);
    }
    Models second(f, 1, 1, 1, "Sample title", 0);
    faultText(second, line);
    assert(!strcmp(line, "931A04 20") && name(second) == 1 && glyph(second, index_model) == 1);
}

static void titleWindow() {
    Faults f;
    assert(f.parse("12 480D22 09\n"));
    Models m(f, 0, 1, 1, "Sample title", 0);
    assert(letter(m, 0) == 'S' && letter(m, 11) == 'e' && letter(m, 12) == ' ' && letter(m, text_cells - 1) == ' ');
    Models shifted(f, 0, 1, 1, "Sample title", 7);
    assert(letter(shifted, 0) == 't' && letter(shifted, 4) == 'e' && letter(shifted, 5) == ' ');
    Models odd(f, 0, 1, 1, "caf\xc3\xa9", 0);
    assert(letter(odd, 3) == '?' && letter(odd, 4) == '?');
    assert(Models::size == 57 && sizeof m.ids / sizeof m.ids[0] == Models::size);
    assert(Models::size + unit_count <= 60);
    assert(split_model == first_model + Models::size - 1);
}

static void unitNames() {
    assert(unit_name(0x12) == 0 && unit_name(0x18) == 1 && unit_name(0x29) == 2);
    assert(unit_name(0x60) == unit_unknown && unit_name(0x63) == unit_unknown && unit_name(0) == unit_unknown);
    Faults f;
    assert(f.parse("5A 000001 01\n"));
    assert(name(Models(f, 0, 1, 1, "", 0)) == unit_unknown);
}

static void overview() {
    Faults f;
    // nothing heard yet: every unit reading, and the same when the wait is over it is no answer
    Models reading(f, false, no_unit, "Reading the fault memory");
    for (unsigned i = 0; i < unit_count; ++i) {
        assert(id(reading, row_name_model + i) == names_base + i && row(reading, i) == status_reading);
    }
    assert(id(reading, first_model) == overview_full && id(reading, split_model) == overview_split);
    assert(letter(reading, 0) == 'R');
    for (unsigned i = 0; i < unit_count; ++i) assert(row(Models(f, true, no_unit, ""), i) == status_silent);
    // all three answered: no faults, one fault, three faults
    assert(f.parse("U 12 A\nU 18 A\nU 29 A\n12 000001 09\n29 000001 09\n29 000002 09\n29 000003 09\n"));
    Models answered(f, false, no_unit, "x");
    assert(row(answered, 0) == status_faults && row(answered, 1) == status_clear);
    assert(row(answered, 2) == status_faults + 2);
    // one that did not answer, and one the reader has not reached
    assert(f.parse("U 12 N\nU 18 A\n"));
    Models mixed(f, false, no_unit, "x");
    assert(row(mixed, 0) == status_silent && row(mixed, 1) == status_clear && row(mixed, 2) == status_reading);
    assert(row(Models(f, true, no_unit, "x"), 2) == status_silent);
    // the fault cells of the overview are blank
    assert(glyph(answered, index_model) == glyph_blank && glyph(answered, total_model) == glyph_blank);
    assert(glyph(answered, code_model) == glyph_blank && glyph(answered, status_model + 1) == glyph_blank);
    assert(name(answered) == unit_blank);
    // the chosen unit shows its name lit, the others as they were
    Models chosen(f, false, 1, "x");
    assert(id(chosen, row_name_model + 1) == lit_base + 1 && id(chosen, row_name_model) == names_base);
    assert(id(chosen, row_name_model + 2) == names_base + 2);
}

static void fullList() {
    Faults f;
    char text[64 * 14 + 14] = "U 12 A\n";
    for (unsigned i = 0; i < 64; ++i) snprintf(text + strlen(text), 14, "12 %06X 01\n", i);
    assert(f.parse(text));
    assert(row(Models(f, false, no_unit, ""), 0) == status_faults + 63);
    Models last(f, 63, 64, 64, "", 0);
    assert(glyph(last, index_model) == 4 && glyph(last, index_model + 1) == 6);
    assert(glyph(last, total_model) == 4 && glyph(last, total_model + 1) == 6 && glyph(last, unit_model) != 6);
}

static void nothingOnShow() {
    Models empty;
    assert(id(empty, first_model) == overview_full && id(empty, split_model) == overview_split);
    assert(glyph(empty, index_model) == glyph_blank && name(empty) == unit_blank);
    for (unsigned i = 0; i < unit_count; ++i) {
        assert(id(empty, row_name_model + i) == names_base + unit_blank && row(empty, i) == status_blank);
    }
    for (unsigned i = 0; i < text_cells; ++i) assert(letter(empty, i) == ' ');
}

int main() {
    faultOnShow();
    titleWindow();
    unitNames();
    overview();
    fullList();
    nothingOnShow();
    puts("fault page: ok");
    return 0;
}
