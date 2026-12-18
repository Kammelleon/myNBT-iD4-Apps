// SPDX-License-Identifier: GPL-3.0-only
// select the image of each cell of the page: the overview of the control units or the fault on show
#ifndef APPS_FAULT_CODES_PAGE_MODELS_HPP
#define APPS_FAULT_CODES_PAGE_MODELS_HPP
#include "apps/fault-codes/page/faults.hpp"
#include "platform/sport-page/images.hpp"
#include <string.h>

namespace fault_page {
// image ids: big glyphs 0 to 9, dash, blank, A to F; a name per unit, "ECU", a blank and the names lit for the chosen
// unit; the small glyphs, the ASCII characters from the blank; the words of an overview row
enum { glyph_dash = 10, glyph_blank = 11, glyph_letter = 12, glyphs_base = 55001, names_base = 55019,
       lit_base = names_base + unit_count + 2, small_base = 55030, status_base = 55130, text_cells = 36 };
enum { no_unit = unit_count };

// the status images: reading, no answer, no faults, a blank, then "1 FAULT" up to "64 FAULTS"
enum { status_reading = 0, status_silent = 1, status_clear = 2, status_blank = 3, status_faults = 4 };

// the backdrops: the overview first, which the page starts with, then the one of a fault
enum { overview_full = 55000, detail_full = 55127, overview_split = 56000, detail_split = 56001 };

// models: the backdrop, the number of the fault and their count, the unit, the code and the status, the title,
// then the rows of the overview and the split backdrop; 64 faults need two digits
enum { first_model = 31, index_model = 32, total_model = 34, unit_model = 36, code_model = 37, status_model = 43,
       text_model = 45, number_cells = 2, row_name_model = text_model + text_cells,
       row_status_model = row_name_model + unit_count, split_model = row_status_model + unit_count };

struct Models : sport_page::ImageSet<first_model, split_model> {
    enum { size = split_model - first_model + 1 };

    void hex(unsigned model, unsigned cells, unsigned value) {
        for (unsigned i = 0; i < cells; ++i) {
            const unsigned nibble = (value >> (4 * i)) & 15;
            at(model + i) = glyphs_base + (nibble < 10 ? nibble : glyph_letter + nibble - 10);
        }
    }

    void fill(unsigned model, unsigned cells, unsigned image) {
        for (unsigned i = 0; i < cells; ++i) at(model + i) = image;
    }

    void title(const char* text, unsigned from) {
        const unsigned length = strlen(text);
        for (unsigned i = 0; i < text_cells; ++i) {
            const unsigned char c = from + i < length ? text[from + i] : ' ';
            at(text_model + i) = small_base + (c >= ' ' && c <= '~' ? c - ' ' : '?' - ' ');
        }
    }

    // the cells of the page that is not on show are blank
    void backdrops(bool overview) {
        at(first_model) = overview ? overview_full : detail_full;
        at(split_model) = overview ? overview_split : detail_split;
    }

    void blankFault() {
        fill(index_model, 2 * number_cells, glyphs_base + glyph_blank);
        fill(code_model, 8, glyphs_base + glyph_blank);
        at(unit_model) = names_base + unit_blank;
    }

    void blankRows() {
        fill(row_name_model, unit_count, names_base + unit_blank);
        fill(row_status_model, unit_count, status_base + status_blank);
    }

    static unsigned statusImage(const Faults& faults, unsigned unit, bool gave_up) {
        const UnitState state = faults.state(unit);
        if (state == unit_unlisted) return gave_up ? status_silent : status_reading;
        if (state == unit_silent) return status_silent;
        const unsigned n = faults.count(unit);
        return n ? status_faults + n - 1 : unsigned(status_clear);
    }

    // nothing on show yet
    Models() {
        backdrops(true);
        blankFault();
        blankRows();
        title("", 0);
    }

    // the overview: each control unit with what it answered, the chosen one lit, and a line of text under them
    Models(const Faults& faults, bool gave_up, unsigned chosen, const char* text) {
        backdrops(true);
        blankFault();
        for (unsigned i = 0; i < unit_count; ++i) {
            at(row_name_model + i) = (i == chosen ? lit_base : names_base) + i;
            at(row_status_model + i) = status_base + statusImage(faults, i, gave_up);
        }
        title(text, 0);
    }

    // a fault of the chosen unit: the entry, its number among the unit's and their count, its title and the first
    // character of the title that shows
    Models(const Faults& faults, unsigned shown, unsigned number_of, unsigned total, const char* text, unsigned from) {
        const Entry& entry = faults.at(shown);
        backdrops(false);
        blankRows();
        number(index_model, glyphs_base, number_cells, number_of, true);
        number(total_model, glyphs_base, number_cells, total, true);
        at(unit_model) = names_base + unit_name(entry.ecu);
        hex(code_model, 6, entry.code);
        hex(status_model, 2, entry.state);
        title(text, from);
    }
};
}
#endif
