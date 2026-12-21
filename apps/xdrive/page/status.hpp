// SPDX-License-Identifier: GPL-3.0-only
// the driven axles, the xDrive function and signed front axle torque over the NBT's own car render
#ifndef APPS_XDRIVE_PAGE_STATUS_HPP
#define APPS_XDRIVE_PAGE_STATUS_HPP
#include "apps/xdrive/page/readings.hpp"
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/screen.hpp"

namespace sport_page {
void reportXDrive(const xdrive::Readings& data);

class XDrive : public Screen {
public:
    XDrive() : logged_(0), pound_feet_(false) {}
    unsigned first() const { return 200; }
    unsigned count() const { return 10; }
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

    void units(const units::Choice& choice) { pound_feet_ = choice.pound_feet; }

    void select(const SportData&, unsigned* ids) {
        draw(data_, pound_feet_, ids);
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
    void blank(unsigned* ids) { draw(xdrive::Readings(), pound_feet_, ids); }

private:
    // below this estimate the front axle counts as not driven; it only chooses the light and the headline
    enum { torque_log_ms = 2000, front_nm = 10 };
    xdrive::Readings data_, previous_;
    uint64_t logged_;
    bool pound_feet_;

    static bool front(const xdrive::Readings& d) {
        const int nm = d.torqueNm();
        return nm >= front_nm || nm <= -front_nm;
    }

    static unsigned headline(const xdrive::Readings& d) {
        if ((d.present & xdrive::identities) == xdrive::identities && !d.supported()) return 55005;
        if (!d.validTorque()) return 55002;
        return front(d) ? 55003 : 55004;
    }

    static void torque(const xdrive::Readings& d, bool pound_feet, unsigned* ids) {
        for (unsigned i = 0; i < 5; ++i) ids[i] = 55024;
        if (!d.validTorque()) {
            ids[2] = ids[3] = ids[4] = 55023;
            return;
        }
        const int nm = d.torqueNm();
        const int shown = pound_feet ? units::pound_feet(nm) : nm;
        unsigned magnitude = unsigned(shown < 0 ? -shown : shown), pos = 5;
        do {
            ids[--pos] = 55013 + magnitude % 10;
            magnitude /= 10;
        } while (magnitude);
        if (shown < 0) ids[--pos] = 55023;
    }

    static void draw(const xdrive::Readings& d, bool pound_feet, unsigned* ids) {
        using namespace xdrive;
        const bool known = d.has(Function);
        ids[0] = pound_feet ? 55001 : 55000;
        ids[1] = headline(d);
        ids[2] = known && d.value[Function] == 1 ? 55007 : 55006;
        ids[3] = known && d.value[Function] == 0 ? 55009 : 55008;
        ids[4] = !d.validTorque() ? 55010 : front(d) ? 55012 : 55011;
        torque(d, pound_feet, ids + 5);
    }
};
}
#endif
