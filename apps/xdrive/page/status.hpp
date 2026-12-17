// SPDX-License-Identifier: GPL-3.0-only
// render control unit indices and live status bytes in the native Sport page
#ifndef APPS_XDRIVE_PAGE_STATUS_HPP
#define APPS_XDRIVE_PAGE_STATUS_HPP
#include "apps/xdrive/page/readings.hpp"
#include "platform/sport-page/screen.hpp"

namespace sport_page {
void reportXDrive(const xdrive::Readings& data);

class XDrive : public Screen {
public:
    unsigned first() const { return 200; }
    unsigned count() const { return 26; }
    unsigned readings() const { return 0; }
    void enter() {
        data_ = xdrive::Readings();
        previous_ = data_;
    }
    void expire(uint64_t ms) { data_.expire(ms); }
    unsigned wantedDids(uint64_t) const { return data_.wanted(); }
    void didReply(unsigned i, unsigned raw, uint64_t ms) { data_.accept(i, raw, ms); }
    void didRefused(unsigned i) { data_.reject(i); }

    void select(const SportData&, unsigned* ids) {
        draw(data_, ids);
        if (previous_.state() != data_.state() || previous_.present != data_.present ||
            previous_.value[xdrive::Function] != data_.value[xdrive::Function] ||
            previous_.value[xdrive::Target] != data_.value[xdrive::Target] || previous_.source != data_.source)
            reportXDrive(data_);
        previous_ = data_;
    }
    void blank(unsigned* ids) { draw(xdrive::Readings(), ids); }

private:
    xdrive::Readings data_, previous_;

    static void draw(const xdrive::Readings& data, unsigned* ids) {
        ids[0] = 55000;
        ids[1] = 55001 + data.state();
        unsigned pos = 2;
        for (unsigned i = 0; i <= xdrive::Count; ++i) {
            const unsigned field = i == xdrive::Count ? unsigned(xdrive::Target) : i;
            const unsigned raw = i == xdrive::Count ? data.source : data.value[i];
            const unsigned width = i < xdrive::Function ? 6 : 2;
            for (unsigned n = width; n; --n) {
                const unsigned digit = (raw >> (4*(n-1))) & 15;
                ids[pos++] = (data.present & (1u << field)) ? 55010 + digit : 55026;
            }
        }
    }
};
}
#endif
