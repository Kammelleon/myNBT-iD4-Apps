// SPDX-License-Identifier: GPL-3.0-only
// S3 records through the page: what it asks, shows and logs
#include "apps/battery/page/battery_page.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "lib.so", "want", "did", "loaded", "battery.log",
                                                              "reader.log", "TEST");
using namespace sport_page;

static const char* const diesel = "12 428D 2 0.00025 1 6 0 list\n12 4286 2 0.08 1 -200 0 list\n"
    "12 428C 2 0.009237 1 -50 0 list\n12 4290 1 1 1 0 0 list\n12 4283 2 0.1 1 0 0 list\n"
    "12 4289 1 14.933333 1 0 0 list\n12 428A 1 14.933333 1 0 0 list\n12 428B 1 14.933333 1 0 0 list\n";

struct Shown : BatteryPage {
    unsigned ids[max_images];
    explicit Shown(const char* text = diesel) {
        sport::ChannelScale scales[battery::channels];
        assert(sport::parseChannels(text, scales, battery::channels));
        useChannels(scales);
    }
    void draw(uint64_t ms) {
        expire(ms);
        select(SportData(), ids);
    }
};

static bool logged(const char* text) {
    char buffer[8192] = {};
    const int fd = open(files.page_log, O_RDONLY);
    assert(fd >= 0 && read(fd, buffer, sizeof buffer - 1) > 0);
    close(fd);
    return strstr(buffer, text) != 0;
}

static void withoutTable() {
    Shown p("-\n-\n-\n-\n-\n-\n-\n-\n");
    assert(p.wantedDids(1000) == 0 && p.view().state == battery::View::unset);
    p.didReply(battery::voltage, 30000, 1000);
    // iDrive's charge needs no engine table
    p.deliver(0, "{\"battery\":82}", 1000);
    p.draw(1000);
    assert(p.view().percent.number == 82 && !p.view().volts.valid && p.view().state == battery::View::unset);
    p.deliver(0, "{\"battery\":255}", 2000);
    p.draw(2000);
    // 255 keeps the last charge, marked as old, also on the next visit
    assert(p.view().percent.number == 82 && p.view().old && p.feed(0) && !p.feed(1) && !p.readings());
    p.enter();
    assert(p.view().percent.number == 82 && p.view().old);
    p.deliver(0, "{\"battery\":81}", 3000);
    p.draw(3000);
    assert(p.view().percent.number == 81 && !p.view().old);
}

static void followed() {
    Shown p;
    assert(p.wantedDids(1000) == 0xFF && p.view().state == battery::View::waiting);
    // an idling B47: 13.25 V, half an ampere into the battery
    const unsigned raw[] = {0x7150, 0x09BE, 7362, 28, 135, 0, 0, 0};
    for (unsigned i = 0; i < battery::channels; ++i) p.didReply(i, raw[i], 2000);
    p.deliver(0, "{\"battery\":91}", 2000);
    p.draw(2000);
    battery::View v = p.view();
    assert(v.state == battery::View::steady && v.volts.number == 133 && v.amps.number == 5 && v.celsius.number == 180);
    assert(v.alternator.number == 28 && v.wanted.number == 135 && v.drain.valid && p.wantedDids(2300) == 0x1F);
    unsigned empty[max_images];
    p.blank(empty);
    assert(memcmp(empty, p.ids, p.count() * sizeof *empty));
    p.didReply(battery::current, 2250, 3000);
    assert(p.view().state == battery::View::charging && logged("state=3 dV=133 dA=200"));
    p.didRefused(battery::wanted);
    p.didReply(battery::voltage, 0xFFFF, 3500);
    assert(p.wantedDids(3500) == 0xF && logged("DID 4283 refused") && logged("DID 428D raw=29008\n"));
    // a second visit starts afresh; the test has no channels file
    p.enter();
    assert(p.view().state == battery::View::unset && !p.view().volts.valid);
}

int main() {
    unlink(files.page_log);
    withoutTable();
    followed();
    puts("Battery page verified");
}
