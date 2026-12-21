// SPDX-License-Identifier: GPL-3.0-only
// the driven axles over the NBT's own car render, with the xDrive function and the drive in native iDrive
#ifndef APPS_XDRIVE_PAGE_STATUS_HPP
#define APPS_XDRIVE_PAGE_STATUS_HPP
#include "apps/xdrive/page/readings.hpp"
#include "platform/sport-page/screen.hpp"
#include <stdio.h>

namespace sport_page {
void reportXDrive(const xdrive::Readings& data);

class XDrive : public Screen {
public:
    XDrive() : logged_(0), text_(), tick_() {}
    unsigned first() const { return 200; }
    unsigned count() const { return 1; }
    unsigned firstText() const { return 220; }
    unsigned texts() const { return 1; }
    const char* text(unsigned) const { return text_; }
    unsigned firstTick() const { return 230; }
    unsigned ticks() const { return 2; }
    bool tick(unsigned i) const { return tick_[i % 2]; }
    unsigned readings() const { return 0; }
    void enter() {
        data_ = xdrive::Readings();
        previous_ = data_;
        logged_ = 0;
    }
    void expire(uint64_t ms) { data_.expire(ms); }
    unsigned wantedDids(uint64_t) const { return data_.wanted(); }
    void didReply(unsigned i, unsigned raw, uint64_t ms) { data_.accept(i, raw, ms); }
    void didRefused(unsigned i) { data_.reject(i); }


    void select(const SportData&, unsigned* ids) {
        draw(data_, ids);
        const bool status = previous_.present != data_.present || previous_.refused != data_.refused ||
                            previous_.value[xdrive::Function] != data_.value[xdrive::Function] ||
                            previous_.request() != data_.request() || previous_.source() != data_.source();
        // torque alone changes almost every reply; one line per two seconds keeps the log inside its budget
        const uint64_t at = data_.stamp[xdrive::Actual];
        const bool torque = previous_.value[xdrive::Actual] != data_.value[xdrive::Actual] &&
                            (!logged_ || at - logged_ >= torque_log_ms);
        if (status || torque) {
            reportXDrive(data_);
            logged_ = at;
        }
        previous_ = data_;
    }
    void blank(unsigned* ids) { draw(xdrive::Readings(), ids); }

private:
    // below this estimate the front axle counts as not driven; it only chooses the light and the headline
    enum { torque_log_ms = 2000, front_nm = 10 };
    xdrive::Readings data_, previous_;
    uint64_t logged_;
    char text_[text_size];
    bool tick_[2];

    static bool front(const xdrive::Readings& d) {
        const int nm = d.torqueNm();
        return nm >= front_nm || nm <= -front_nm;
    }

    static const char* headline(const xdrive::Readings& d) {
        using namespace xdrive;
        if ((d.present & identities) == identities && !d.supported()) return "Not supported in this car.";
        if (!d.validTorque()) return "No xDrive data.";
        return front(d) ? "All-wheel drive." : "Rear-wheel drive.";
    }

    void draw(const xdrive::Readings& d, unsigned* ids) {
        using namespace xdrive;
        ids[0] = !d.validTorque() ? 55000 : front(d) ? 55002 : 55001;
        snprintf(text_, sizeof text_, "%s", headline(d));
        tick_[0] = d.has(Function) && d.value[Function] == 1;
        tick_[1] = d.has(Function) && d.value[Function] == 0;
    }
};
}
#endif
