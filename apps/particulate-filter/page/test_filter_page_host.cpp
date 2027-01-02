// SPDX-License-Identifier: GPL-3.0-only
// S3 records through the page: what it asks, shows and logs
#include "apps/particulate-filter/sample_channels.hpp"
#include "apps/particulate-filter/page/filter_page.hpp"

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "lib.so", "want", "did", "loaded", "filter.log",
                                                              "reader.log", "TEST");
using namespace sport_page;
namespace filter = particulate;

struct Shown : FilterPage {
    unsigned ids[max_images];
    void answer(const filter::Round& round, uint64_t ms) {
        for (unsigned i = 0; i < filter::channels; ++i) didReply(i, round.raw[i], ms);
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
    Shown p;
    p.enter();
    assert(p.view().state == filter::View::unset && p.wantedDids(1000) == 0 && p.readings() == 0);
    p.didReply(0, filter::word_running, 1000);
    assert(p.view().state == filter::View::unset);
    // a petrol engine's table has none of the values
    const filter::SampleScales none("-\n-\n-\n-\n-\n-\n-\n-\n-\n-\n-\n-\n-\n");
    p.useChannels(none.scales);
    assert(p.view().state == filter::View::unset && p.wantedDids(1000) == 0);
}

static void followed() {
    Shown p;
    const filter::SampleScales table;
    p.useChannels(table.scales);
    assert(p.wantedDids(1000) == (1u << filter::channels) - 1);
    filter::Round round;
    // the words come before the exhaust temperature, without which the first round says nothing
    p.answer(round, 1000);
    assert(p.view().state == filter::View::waiting && p.view().soot_dg.number == 184);
    p.answer(round, 2000);
    assert(p.view().state == filter::View::idle);
    // the last model is the button's picture: blue, and orange while the filter burns
    assert(p.ids[p.count() - 1] == 55400);
    round.raw[filter::mode] = filter::word_running;
    round.raw[filter::exhaust] = filter::exhaust_raw(612);
    p.answer(round, 4000);
    p.answer(round, 6000);
    assert(p.view().burning() && p.view().whole && p.view().seconds == 2);
    assert(p.ids[p.count() - 1] == 55401);
    unsigned empty[max_images];
    p.blank(empty);
    assert(memcmp(empty, p.ids, p.count() * sizeof *empty));
    assert(logged("DID 467E raw=1048577") && logged("mode=00140002") && logged("soot_dg=184"));
    // a second visit starts afresh; the test has no channels file
    p.enter();
    assert(p.view().state == filter::View::unset && !p.view().seconds);
}

static void refused() {
    Shown p;
    const filter::SampleScales table;
    p.useChannels(table.scales);
    p.didRefused(filter::mode);
    assert(!(p.wantedDids(1000) & 1u) && logged("DID 467E refused"));
    p.didReply(filter::soot, filter::soot_raw(20), 1000);
    assert(p.view().state == filter::View::unknown);
    p.didReply(filter::exhaust, 0xFFFF, 1000);
    assert(logged("DID 44EF raw=65535 rejected"));
}

int main() {
    unlink(files.page_log);
    withoutTable();
    followed();
    refused();
    puts("Particulate filter page verified");
}
