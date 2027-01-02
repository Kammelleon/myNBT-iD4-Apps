// SPDX-License-Identifier: GPL-3.0-only
// replies through the page: what it asks for, shows and logs
#include "apps/oil-pressure/page/pressure_page.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "lib.so", "want", "did", "loaded", "pressure.log",
                                                              "reader.log", "TEST");
using namespace sport_page;

struct Shown : PressurePage {
    unsigned ids[max_images];
    void draw(uint64_t ms, int rpm) {
        const SportData data = {rpm, 0, 0, 0, 88, SPORT_RPM | SPORT_OIL};
        expire(ms);
        select(data, ids);
    }
};

static bool logged(const char* text) {
    char buffer[8192] = {};
    const int fd = open(files.page_log, O_RDONLY);
    assert(fd >= 0 && read(fd, buffer, sizeof buffer - 1) > 0);
    close(fd);
    return strstr(buffer, text) != 0;
}

int main() {
    unlink(files.page_log);
    Shown p;
    p.enter();
    p.draw(1000, 700);
    assert(!p.wantedDids(1000) && !strcmp(p.text(Models::state), "No engine set") && !p.feed(0));
    sport::ChannelScale scales[oil::channels];
    assert(sport::parseChannels("12 586F 2 1 1 0 1\n12 4201 2 0.0390625 1 0 0\n12 4408 2 0.1 1 0 1\n"
                               "12 5862 2 1 1 0 0\n", scales, 4));
    p.useChannels(scales);
    p.draw(1000, 700);
    assert(p.wantedDids(1000) == 3 && !strcmp(p.text(Models::state), "Waiting"));
    p.didReply(oil::ambient, 25600, 1100);
    p.didReply(oil::pressure, 2816, 6500);
    p.didReply(oil::sensor, 0x8000, 6600);
    p.didReply(oil::target, 1500, 6650);
    p.draw(6700, 700);
    assert(!strcmp(p.text(Models::value), "1.8") && !strcmp(p.text(Models::values + 1), "1.8"));
    assert(!strcmp(p.text(Models::values + 2), "88") && logged("channel 2 raw=32768 rejected"));
    p.draw(9300, 700);
    p.draw(11900, 700);
    assert(!strcmp(p.text(Models::values), "1.8"));
    p.draw(22000, 700);
    assert(logged("lowest=182 highest=182 rpm=700 celsius=88"));
    assert(logged("raw 586F=2816 5862=1500 4201=25600"));
    p.didRefused(oil::sensor);
    assert(p.wantedDids(22000) == 9 && logged("channel 2 refused"));
    unsigned empty[max_images];
    p.blank(empty);
    assert(!strcmp(p.text(Models::value), "-"));
    puts("Oil pressure page verified");
}
