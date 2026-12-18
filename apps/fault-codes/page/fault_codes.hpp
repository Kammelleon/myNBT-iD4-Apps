// SPDX-License-Identifier: GPL-3.0-only
// the Fault codes screen: the knob turns through the control units, a press opens one and shows its faults in turn
#ifndef APPS_FAULT_CODES_PAGE_FAULT_CODES_HPP
#define APPS_FAULT_CODES_PAGE_FAULT_CODES_HPP
#include "apps/fault-codes/home.h"
#include "apps/fault-codes/page/marquee.hpp"
#include "apps/fault-codes/page/models.hpp"
#include "apps/fault-codes/page/record.hpp"
#include "apps/fault-codes/page/texts.hpp"
#include "apps/fault-codes/ram_files.h"
#include "platform/sport-page/sport-page.hpp"

namespace sport_page {
class FaultCodes : public Screen {
public:
    // a unit that has not been heard of by then does not answer: the reader needs about 25 seconds at most
    enum { give_up_ms = 30000 };

    explicit FaultCodes(const char* record = RAM3_FAULTS_RECORD, const char* texts = FAULTS_TEXTS)
        : path_(record), texts_(texts) {
        enter();
    }
    unsigned first() const { return fault_page::first_model; }
    unsigned count() const { return fault_page::Models::size; }
    unsigned readings() const { return 0; }
    unsigned buttons() const { return fault_page::unit_count; }
    const char* program() const { return FAULTS_PROGRAM; }
    void enter() {
        faults_ = fault_page::Faults();
        record_ = fault_page::Record();
        detail_ = gave_up_ = false;
        chosen_ = fault_page::no_unit;
        shown_ = from_ = 0;
        key_ = ~0ULL;
        since_ms_ = 0;
        title_[0] = 0;
    }

    // the knob on a unit's button lights the unit; on another unit's button the faults give way to the overview
    void point(unsigned unit) {
        if (unit >= fault_page::unit_count) return;
        if (unit != chosen_) detail_ = false;
        chosen_ = unit;
    }

    // a press opens the unit's faults, shows the next one, and after the last the overview comes back
    void press(unsigned unit) {
        if (unit >= fault_page::unit_count) return;
        if (detail_ && unit == chosen_) {
            if (++shown_ >= faults_.count(chosen_)) detail_ = false;
            return;
        }
        chosen_ = unit;
        detail_ = faults_.count(unit) != 0;
        shown_ = 0;
    }

    void expire(uint64_t ms) {
        record_.poll(ms, path_, faults_);
        gave_up_ = ms - record_.since_ms() >= give_up_ms;
        if (detail_ && shown_ >= faults_.count(chosen_)) detail_ = false;
        const uint64_t key = keyOf();
        if (key != key_) {
            key_ = key;
            since_ms_ = ms;
            describe();
        }
        from_ = fault_page::marquee(strlen(title_), fault_page::text_cells, ms - since_ms_);
    }

    void select(const SportData&, unsigned* ids) {
        if (detail_) copy(fault_page::Models(faults_, entry(), shown_ + 1, faults_.count(chosen_), title_, from_), ids);
        else copy(fault_page::Models(faults_, gave_up_, chosen_, title_), ids);
    }
    void blank(unsigned* ids) { copy(fault_page::Models(), ids); }

private:
    // the index in the record of the fault on show: the shown_th fault of the chosen unit
    unsigned entry() const {
        unsigned n = shown_;
        for (unsigned i = 0; i < faults_.count(); ++i)
            if (faults_.at(i).ecu == fault_page::units[chosen_].ecu && !n--) return i;
        return 0;
    }

    // every named unit has been asked, or too long has passed to wait for the others
    bool settled() const { return faults_.asked() || gave_up_; }

    unsigned answered() const {
        unsigned n = 0;
        for (unsigned i = 0; i < fault_page::unit_count; ++i) n += faults_.state(i) == fault_page::unit_answered;
        return n;
    }

    // what the line under the overview says; the detail's line is the title of the fault
    const char* overview() const {
        if (chosen_ != fault_page::no_unit && faults_.count(chosen_)) return "Press to open, turn to change unit";
        if (!settled()) return "Reading the fault memory";
        if (faults_.count()) return "Turn the knob to choose a unit";
        if (!answered()) return "No answer from the control units";
        return answered() < fault_page::unit_count ? "No faults in units that answered" : "No faults stored";
    }

    // a different key restarts the line: another fault, or another text (the texts are literals) on the overview
    uint64_t keyOf() const {
        if (!detail_) {
            return uint64_t(reinterpret_cast<uintptr_t>(overview()));
        }
        const fault_page::Entry& e = faults_.at(entry());
        return 1ULL << 63 | uint64_t(e.ecu) << 32 | e.code;
    }

    // a code with no title in the file says so: the file leaves out codes the control unit variants word differently
    void describe() {
        if (!detail_) snprintf(title_, sizeof title_, "%s", overview());
        else if (!texts_.find(faults_.at(entry()).ecu, faults_.at(entry()).code, title_, sizeof title_))
            snprintf(title_, sizeof title_, "No description for this code");
    }

    const char* path_;
    fault_page::Texts texts_;
    fault_page::Faults faults_;
    fault_page::Record record_;
    bool detail_, gave_up_;
    unsigned chosen_, shown_, from_;
    uint64_t key_, since_ms_;
    char title_[fault_page::title_bytes];
};
}
#endif
