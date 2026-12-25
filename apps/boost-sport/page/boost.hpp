// SPDX-License-Identifier: GPL-3.0-only
// the Boost screen: engine speed, road speed, torque and both temperatures on installed scales
#ifndef APPS_BOOST_SPORT_PAGE_BOOST_HPP
#define APPS_BOOST_SPORT_PAGE_BOOST_HPP
#include "apps/boost-sport/style.hpp"
#include "apps/boost-sport/page/scales.hpp"
#include "platform/sport-page/sport-page.hpp"
#include "platform/sport-page/oil_sensor.hpp"
#include "platform/sport-page/styled_screen.hpp"

#include "apps/boost-sport/home.h"

namespace sport_page {
class Boost : public StyledScreen<Models> {
public:
    Boost() : units_(units::metric_units()) { scales_.select(8000, 700); }
    void select(const SportData& data, unsigned* ids) { draw(oil_.measured(data), ids); }
    void blank(unsigned* ids) { draw(SportData(), ids); }
    void enter() {
        configure();
        sport::ChannelScale scale;
        const bool loaded = sport::readChannels(SPORT_CHANNELS, &scale, 1);
        oil_.enter(scale, loaded);
    }
    // the install's channels file for tests
    void useChannels(const sport::ChannelScale& scale) { oil_.enter(scale, true); }
    void expire(uint64_t now) { oil_.expire(now); }
    unsigned wantedDids(uint64_t now) const { return oil_.wanted(now); }
    void didReply(unsigned i, unsigned raw, uint64_t ms) {
        if (!i) oil_.reply(raw, ms);
    }
    void didRefused(unsigned i) {
        if (!i) oil_.refuse();
    }
    void units(const units::Choice& choice) { units_ = choice; }

private:
    void draw(const SportData& data, unsigned* ids) {
        Models target;
        target.select(data, scales_, units_);
        show(target, ids);
    }

    void configure() {
        const int fd = open(SPORT_HOME "/scales.cfg", O_RDONLY | O_NONBLOCK);
        unsigned rpm = 0, nm = 0;
        if (fd >= 0) {
            char text[33];
            struct stat st;
            const ssize_t n = fstat(fd, &st) == 0 && S_ISREG(st.st_mode) ? read(fd, text, sizeof text) : -1;
            close(fd);
            if (n > 0 && n == st.st_size && sport_config::parse(text, size_t(n), rpm, nm) && scales_.select(rpm, nm))
                return;
        }
        note("invalid or absent scales.cfg, using 8000 rpm 700 Nm");
        scales_.select(8000, 700);
    }
    Scales scales_;
    units::Choice units_;
    OilSensor oil_;
};
}
#endif
