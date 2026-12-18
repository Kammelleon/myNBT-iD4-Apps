// SPDX-License-Identifier: GPL-3.0-only
// the reader's record: which control units answered and the faults they hold
#ifndef APPS_FAULT_CODES_PAGE_FAULTS_HPP
#define APPS_FAULT_CODES_PAGE_FAULTS_HPP
#include "apps/fault-codes/page/units.hpp"
#include <stdint.h>
#include <stdlib.h>

namespace fault_page {
enum { max_faults = 64 };

struct Entry {
    unsigned ecu, code, state;
};

// what the record says of a named control unit: it was not asked yet, it answered or it did not
enum UnitState { unit_unlisted, unit_answered, unit_silent };

// "U" lines, one per control unit asked, then one line per fault: unit, code and status byte, all in hex
class Faults {
public:
    Faults() : count_(0), known_(false) {
        for (unsigned i = 0; i < unit_count; ++i) states_[i] = unit_unlisted;
    }

    bool known() const { return known_; }
    unsigned count() const { return count_; }
    const Entry& at(unsigned i) const { return items_[i]; }
    UnitState state(unsigned unit) const { return states_[unit]; }

    unsigned count(unsigned unit) const {
        unsigned n = 0;
        if (unit >= unit_count) return 0;
        for (unsigned i = 0; i < count_; ++i) n += items_[i].ecu == units[unit].ecu;
        return n;
    }

    // every named unit has been asked
    bool asked() const {
        for (unsigned i = 0; i < unit_count; ++i)
            if (states_[i] == unit_unlisted) return false;
        return true;
    }

    // a record that does not parse as a whole leaves the list as it was
    bool parse(const char* text) {
        Faults next;
        while (*text) {
            if (!next.line(text)) return false;
            while (*text && *text++ != '\n') {}
        }
        next.known_ = true;
        *this = next;
        return true;
    }

private:
    static bool field(const char*& text, unsigned max, unsigned& value) {
        char* end;
        if (*text == ' ') ++text;
        if (*text <= ' ' || *text == '+' || *text == '-') return false;
        const unsigned long n = strtoul(text, &end, 16);
        if (end == text || n > max) return false;
        value = n;
        text = end;
        return true;
    }

    bool unitLine(const char* text) {
        unsigned ecu;
        if (*++text != ' ') return false;
        if (!field(text, 0xFF, ecu) || *text++ != ' ' || (*text != 'A' && *text != 'N')) return false;
        const bool answered = *text++ == 'A';
        if (*text != '\n' && *text) return false;
        const unsigned unit = unit_name(ecu);
        if (unit != unit_unknown) states_[unit] = answered ? unit_answered : unit_silent;
        return true;
    }

    bool line(const char* text) {
        if (*text == 'U') return unitLine(text);
        Entry e;
        if (count_ == max_faults) return false;
        if (!field(text, 0xFF, e.ecu) || !field(text, 0xFFFFFF, e.code) || !field(text, 0xFF, e.state)) return false;
        if (*text != '\n' && *text) return false;
        items_[count_++] = e;
        return true;
    }

    Entry items_[max_faults];
    UnitState states_[unit_count];
    unsigned count_;
    bool known_;
};
}
#endif
