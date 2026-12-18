// SPDX-License-Identifier: GPL-3.0-only
// shared by the host tests of the Fault codes screen: the files, one visit to the page and how to read its cells
#ifndef APPS_FAULT_CODES_PAGE_TEST_VISIT_HPP
#define APPS_FAULT_CODES_PAGE_TEST_VISIT_HPP
#include "apps/fault-codes/page/fault_codes.hpp"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

using namespace fault_page;

static char record[64], texts[64];

static void write(const char* path, const char* text) {
    FILE* f = fopen(path, "w");
    assert(f);
    fputs(text, f);
    fclose(f);
}

static unsigned glyph(const unsigned* ids, unsigned model) {
    return ids[model - first_model] - glyphs_base;
}
static char letter(const unsigned* ids, unsigned i) {
    return ' ' + ids[text_model + i - first_model] - small_base;
}
static unsigned row(const unsigned* ids, unsigned unit) {
    return ids[row_status_model + unit - first_model] - status_base;
}
static bool overview(const unsigned* ids) {
    return ids[0] == overview_full && ids[split_model - first_model] == overview_split;
}

static std::string title(const unsigned* ids) {
    std::string out;
    for (unsigned i = 0; i < text_cells; ++i) out += letter(ids, i);
    out.erase(out.find_last_not_of(' ') + 1);
    return out;
}

// one screen at a time: the record changes, time passes, and the page is read
struct Visit {
    sport_page::FaultCodes screen;
    unsigned ids[80];
    SportData data;
    uint64_t now;
    Visit() : screen(record, texts), data(), now(10000) {
        remove(record);
        screen.enter();
        tick(0);
    }
    void tick(unsigned ms) {
        now += ms;
        screen.expire(now);
        screen.select(data, ids);
    }
};

inline unsigned name_of_row(const unsigned* ids, unsigned unit) { return ids[row_name_model + unit - first_model]; }

// the unit that is lit on the overview, or the number of units when none is
inline unsigned lit(const unsigned* ids) {
    for (unsigned i = 0; i < unit_count; ++i)
        if (name_of_row(ids, i) == lit_base + i) return i;
    return no_unit;
}

// the files the tests work in
static void files() {
    char names[2][24] = {"/tmp/fault_rec_XXXXXX", "/tmp/fault_txt_XXXXXX"};
    for (int i = 0; i < 2; ++i) close(mkstemp(names[i]));
    strcpy(record, names[0]);
    strcpy(texts, names[1]);
    write(texts, "12 000059 Internal DME fault\n12 000090 This is a long title that does not fit in the window at all\n"
                 "18 005016 Sensor supply voltage\n");
}

static void remove_files() {
    remove(record);
    remove(texts);
}
#endif
