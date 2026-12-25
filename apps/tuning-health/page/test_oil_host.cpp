// SPDX-License-Identifier: GPL-3.0-only
// the Health page's oil from the engine's own sensor beside iDrive's value
#include "apps/tuning-health/page/screen.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "health.so", "want", "did", "loaded",
    "health.log", "reader.log", "HEALTH");

using namespace sport_page;
enum { oil_bit = 1u << Health::oil_channel };

static void use(Health& page, const char* oil) {
    char text[512];
    snprintf(text, sizeof text, "12 4841 2 0.15259 1 0 0 list\n12 42C8 2 0.091554 1 0 0 list\n"
             "12 4748 2 0.0045777 1 0 0 list\n12 4715 2 0.0045777 1 0 0 list\n12 4AF4 2 0.001 1 0 0 list\n-\n"
             "12 4843 2 0.01 1 -100 0 list\n12 4CF0 2 0.030518 1 0 0 list\n%s\n", oil);
    sport::ChannelScale scales[Health::channels];
    assert(sport::parseChannels(text, scales, Health::channels));
    page.enter();
    page.useChannels(scales);
}

// the page shows what one without the sensor shows for this temperature from iDrive; null for no temperature
static bool shows(Health& page, unsigned ms, const char* oil) {
    unsigned ids[max_images], wanted[max_images];
    char text[80];
    page.deliver(0, "{\"temperature\":{\"oil\":108,\"engine\":96}}", ms);
    page.expire(ms);
    page.select(SportData(), ids);
    Health plain;
    use(plain, "-");
    snprintf(text, sizeof text, "{\"temperature\":{\"oil\":%s,\"engine\":96}}", oil ? oil : "null");
    plain.deliver(0, text, ms);
    plain.expire(ms);
    plain.select(SportData(), wanted);
    return !memcmp(ids, wanted, page.count() * sizeof(unsigned));
}

int main() {
    assert(sport::channelCount == Health::channels && sport::channels[Health::oil_channel].did == 0x4425);
    Health page, without;
    use(without, "-");
    assert(!(without.wantedDids(1000) & oil_bit) && shows(without, 1000, "108"));
    use(page, "12 4517 2 0.01 1 -100 0 list");
    assert((page.wantedDids(1000) & oil_bit) && shows(page, 1000, 0));
    page.didReply(Health::oil_channel, 19220, 1500);
    // the sensor's reading outlives the three seconds of iDrive's values
    assert(shows(page, 1500, "92") && !(page.wantedDids(1500) & oil_bit) && shows(page, 7500, "92"));
    assert(shows(page, 7501, 0) && shows(page, 16499, 0) && shows(page, 16500, "108"));
    page.didReply(Health::oil_channel, 19320, 17000);
    assert(shows(page, 17000, "93"));
    page.didRefused(Health::oil_channel);
    assert(shows(page, 17100, "108") && !(page.wantedDids(30000) & oil_bit));
    // a visit whose sensor never answers
    use(page, "12 4517 2 0.01 1 -100 0 list");
    assert(shows(page, 40000, 0) && shows(page, 43999, 0) && shows(page, 44000, "108"));
    // one that stays silent while the others answer is given up, so that the reader goes on with them
    use(page, "12 4425 2 0.1 1 0 1");
    page.didReply(HEALTH_RAIL, 10000, 50000);
    page.didReply(HEALTH_RAIL, 10000, 59999);
    assert(page.wantedDids(59999) & oil_bit);
    page.didReply(HEALTH_RAIL, 10000, 60000);
    // the rail reading has expired by the second look, so only the oil is left to compare
    assert(!(page.wantedDids(60000) & oil_bit) && shows(page, 70000, "108"));
    // before the ignition is on nobody answers, and it is asked for as long as the rest
    use(page, "12 4425 2 0.1 1 0 1");
    assert(page.wantedDids(200000) & oil_bit);
    page.didReply(HEALTH_RAIL, 10000, 200000);
    page.didReply(Health::oil_channel, 920, 201000);
    page.didReply(HEALTH_RAIL, 10000, 230000);
    assert(page.wantedDids(230000) & oil_bit);
    puts("Health oil sensor passed");
}
