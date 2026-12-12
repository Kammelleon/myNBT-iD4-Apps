// SPDX-License-Identifier: GPL-3.0-only
// native string models for summaries, fault rows and clear results
#include "apps/fault-codes/page/page.hpp"
#include <ctype.h>
#include <string.h>

namespace faults {
static void summary(const UnitResult& entry, char* text, size_t capacity) {
    switch (entry.state) {
    case ok:
        if (entry.omitted) snprintf(text, capacity, "%u faults shown, %u more", entry.count, entry.omitted);
        else if (entry.count) snprintf(text, capacity, "%u %s", entry.count, entry.count == 1 ? "fault" : "faults");
        else snprintf(text, capacity, "no faults");
        break;
    case no_reply: snprintf(text, capacity, "no reply"); break;
    case refused: snprintf(text, capacity, "refused (%s)", entry.refusal); break;
    case incomplete: snprintf(text, capacity, "incomplete response (%u listed)", entry.count); break;
    case busy: snprintf(text, capacity, "diagnostic reader busy"); break;
    default: snprintf(text, capacity, "no reading");
    }
}

static void progressLine(const Progress& progress, char* text, size_t capacity) {
    static const char* const steps[] = {
        "Waiting for diagnostic reader ...", "Identifying", "Reading", "Clearing", "Reading again"
    };
    if (progress.step == waiting_lock || progress.unit == all) {
        snprintf(text, capacity, "%s%s", steps[progress.step], progress.step == waiting_lock ? "" : " ...");
        return;
    }
    char unit[32];
    snprintf(unit, sizeof unit, "%s", unitName(progress.unit));
    unit[0] = char(tolower(unit[0]));
    snprintf(text, capacity, "%s %s ...", steps[progress.step], unit);
}

static const char* description(const Fault& fault) {
    return fault.text[0] ? fault.text : "Description unavailable";
}

void Page::row(unsigned state, unsigned index, const char* text, bool hide_empty) {
    if (drawn_[index] && !strcmp(shown_[index], text)) return;
    drawn_[index] = updateModel(model(state, index), text);
    if (drawn_[index]) snprintf(shown_[index], sizeof shown_[index], "%s", text);
    if (hide_empty) {
        static bmw::Parcel show(true), hide(false);
        setProperty(component(state, index), 3, *text ? show : hide);
        setProperty(component(state, index), 1, *text ? show : hide);
    }
}

void Page::draw() {
    if (focused_ == home) drawHome(focused_);
    else if (isUnit(focused_)) drawUnit(focused_);
    else if (isDetail(focused_)) drawDetail(focused_);
    else if (isResult(focused_)) drawResult(focused_);
}

void Page::drawHome(unsigned state) {
    char text[160];
    for (unsigned i = 0; i < all; ++i) {
        char status[96];
        summary(units_[i], status, sizeof status);
        snprintf(text, sizeof text, "%s  %s", unitName(Unit(i)), status);
        row(state, i + 1, show_units_ ? text : "", true);
    }
    Progress progress;
    if (reader_.operation.kind == read_memory && reader_.progress(progress)) progressLine(progress, text, sizeof text);
    else snprintf(text, sizeof text, "%s", read_line_);
    row(state, 3, text, true);
}

void Page::drawUnit(unsigned state) {
    const Unit unit = stateUnit(state, unit_base, page_count);
    const unsigned page = (state - unit_base) % page_count;
    const UnitResult& entry = units_[unit];
    const Range rows = range(page, entry.count);
    char text[160];
    for (unsigned slot = 0; slot < page_size && page * page_size + slot < fault_limit; ++slot) {
        if (rows.first + slot >= rows.last) text[0] = 0;
        else {
            const Fault& fault = entry.faults[rows.first + slot];
            const char* full = description(fault);
            snprintf(text, sizeof text, "%s  %.48s%s  %s",
                     fault.code, full, strlen(full) > 48 ? "..." : "", presence(fault.status));
        }
        row(state, slot, text, true);
    }
    summary(entry, text, sizeof text);
    row(state, heading_row, text);
    if (page + 1 < page_count) row(state, more_row, rows.more ? "More" : "", true);
    if (entry.omitted && !rows.more && rows.last == entry.count)
        snprintf(text, sizeof text, "%u additional faults were omitted by the reader.", entry.omitted);
    else text[0] = 0;
    row(state, notice_row, text, true);
}

void Page::drawResult(unsigned state) {
    const Unit unit = stateUnit(state, result_base);
    char text[160];
    Progress progress;
    if (reader_.operation.kind == clear_memory && reader_.operation.unit == unit && reader_.progress(progress))
        progressLine(progress, text, sizeof text);
    else snprintf(text, sizeof text, "%s", *clear_line_[unit] ? clear_line_[unit] : "No clear request to show.");
    row(state, 0, text);
    if (units_[unit].state) summary(units_[unit], text, sizeof text);
    else text[0] = 0;
    row(state, 1, text, true);
}

static const char* wrap(const char* source, char (&text)[56]) {
    size_t count = strlen(source);
    if (count >= sizeof text) {
        count = sizeof text - 1;
        size_t space = count;
        while (space && source[space] != ' ') --space;
        if (space >= 40) count = space;
    }
    memcpy(text, source, count);
    text[count] = 0;
    source += count;
    while (*source == ' ') ++source;
    return source;
}

void Page::drawDetail(unsigned state) {
    const Unit unit = stateUnit(state, detail_base, page_size);
    const unsigned slot = (state - detail_base) % page_size;
    const unsigned index = unit_page_[unit] * page_size + slot;
    const UnitResult& entry = units_[unit];
    const Fault* fault = index < entry.count ? &entry.faults[index] : 0;
    row(state, 0, fault ? fault->code : "Fault unavailable");
    row(state, 1, unitName(unit));
    const char* source = fault ? description(*fault) : "";
    for (unsigned i = 0; i < 3; ++i) {
        char text[56];
        source = wrap(source, text);
        row(state, 2 + i, text, true);
    }
    static const char* const labels[] = {
        "Test failed now", "Pending", "Confirmed", "Failed since last clear", "Warning lamp requested"
    };
    static const unsigned masks[] = {1, 4, 8, 32, 128};
    for (unsigned i = 0; i < 5; ++i) {
        char text[64] = "";
        if (fault) snprintf(text, sizeof text, "%s: %s", labels[i], fault->status & masks[i] ? "Yes" : "No");
        row(state, 5 + i, text, true);
    }
}
}
