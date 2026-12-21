// SPDX-License-Identifier: GPL-3.0-only
// simulated CDS and S3 deliveries through the temperature screen
#include "apps/engine-temperatures/page/temperatures.hpp"
#include "platform/sport-page/cds.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "lib.so", "want", "did", "loaded",
                                                              "temperatures.log", "reader.log", "TEST");
using namespace sport_page;

struct View : Temperatures {
    unsigned ids[max_images];
    void show(uint64_t ms, SportData data = SportData()) {
        expire(ms);
        select(data, ids);
    }
    void empty() {
        unsigned expected[max_images];
        blank(expected);
        assert(!memcmp(expected, ids, count()*sizeof(unsigned)));
    }
};

static void engineFeed() {
    Sample fields[5] = {};
    View v;
    assert(v.first() == 200 && v.count() == 57 && v.readings() == (SPORT_COOLANT | SPORT_OIL));
    assert(cds::accept(coolant, "{\"temperature\":{\"engine\":96,\"oil\":108}}", fields, 1000));
    v.show(5999, display(fields, 5999));
    assert(v.ids[23] == 55093 && v.ids[24] == 55090 && v.ids[4] == 55025 && v.ids[5] == 55028);
    assert(v.ids[25] == 55085 && v.ids[26] == 55084 && v.ids[27] == 55092 && v.ids[11] == 55030);
    assert(v.ids[45] == 55170 && v.ids[46] == 55182);
    v.show(6000, display(fields, 6000));
    v.empty();
    assert(cds::accept(coolant, "{\"temperature\":{\"oil\":200,\"engine\":-40}}", fields, 6001));
    v.show(6001, display(fields, 6001));
    assert(v.ids[20] == 55118 && v.ids[21] == 55112 && v.ids[22] == 55108 && v.ids[2] == 55004);
    assert(v.ids[25] == 55098 && v.ids[27] == 55096 && v.ids[13] == 55050);
    assert(cds::accept(coolant, "{\"temperature\":{\"oil\":-41,\"engine\":201}}", fields, 6002));
    v.show(6002, display(fields, 6002));
    v.empty();
    assert(!cds::accept(coolant, "{\"temperature\":{\"oil\":2.1}}", fields, 6003));
    assert(cds::accept(coolant, "{\"temperature\":{\"engine\":79,\"oil\":null}}", fields, 6004));
    v.show(6004, display(fields, 6004));
    assert(v.ids[23] == 55091 && v.ids[24] == 55093 && v.ids[26] == 55094 && v.ids[45] == 55168);
}

static void diagnostics() {
    View v;
    DidRecord record;
    DidVisit visit = DidVisit();
    assert(!record.parse("S3 1 0 0\n") && !record.parse("S3 0 0 0 0 0 0 0\n"));
    assert(!record.parse("S3 1 0 0 0 0\nextra\n"));
    visit.wanted = v.wantedDids(900);
    assert(visit.wanted == 3 && record.parse("S3 0 1000 115 1100 132\n"));
    visit.collect(v, record, 3, 1100, 900);
    v.show(3100);
    assert(v.wantedDids(3000) == 0 && v.wantedDids(3100) == 1 && v.wantedDids(3101) == 3);
    assert(v.ids[33] == 55092 && v.ids[34] == 55088 && v.ids[16] == 55021);
    assert(v.ids[39] == 55128 && v.ids[40] == 55123 && v.ids[42] == 55152 && v.ids[36] == 55064);
    v.show(7000);
    assert(v.ids[39] == 55128);
    v.show(7001);
    assert(v.ids[39] == 55130 && v.ids[35] == 55052 && v.ids[33] == 55092);
    v.show(7101);
    v.empty();
}

static void ranges() {
    View v;
    v.didReply(0, 255, 7200);
    v.didReply(1, 228, 7200);
    v.show(7200);
    assert(v.ids[39] == 55135 && v.ids[41] == 55133 && v.ids[38] == 55082 && v.ids[19] == 55050);
    v.didReply(0, 256, 7300);
    v.didReply(1, 229, 7300);
    v.show(7300);
    v.empty();
    v.didReply(0, 11, 7400);
    v.didReply(1, 8, 7400);
    v.show(7400);
    assert(v.ids[41] == 55130 && v.ids[40] == 55124 && v.ids[30] == 55118 && v.ids[31] == 55112);
    v.didReply(0, 10, 7500);
    v.didReply(1, 7, 7500);
    v.show(7500);
    v.empty();
    v.didReply(1, 65535, 7510);
    v.didReply(0, 150, 7510);
    v.show(7510);
    assert(v.ids[31] == 55094 && v.ids[39] == 55137 && v.ids[40] == 55138 && v.ids[42] == 55161);
    v.didRefused(0);
    assert(!v.wantedDids(15509) && v.wantedDids(15510) == 2);
    v.didRefused(1);
    v.didReply(1, 132, 10000);
    v.show(10000);
    v.empty();
    assert(!v.wantedDids(10000));
    SportData d = {0, 0, 0, 96, 108, SPORT_COOLANT | SPORT_OIL};
    v.show(10001, d);
    assert(v.ids[45] == 55170 && v.ids[31] == 55094 && v.ids[39] == 55130);
    v.enter();
    assert(v.wantedDids(10000) == 3);
}

static void warmUp() {
    View v;
    SportData d = {0, 0, 0, 78, 79, SPORT_COOLANT | SPORT_OIL};
    for (unsigned i = 0; i <= 10; ++i) {
        v.didReply(1, i == 10 ? 100 : 98, 1000+3000*i);
        v.show(1000+3000*i, d);
    }
    assert(v.ids[45] == 55169 && v.ids[52] == 55197 && v.ids[53] == 55189 && v.ids[56] == 55199);
    d.coolant = 79;
    v.show(32000, d);
    assert(v.ids[46] == 55173 && v.ids[47] == 55175 && v.ids[48] == 55184 && v.ids[49] == 55172);
    d.coolant = 118;
    d.oil = 151;
    v.didReply(1, 169, 33000);
    v.show(33000, d);
    assert(v.ids[20] == 55097 && v.ids[25] == 55097 && v.ids[30] == 55097 && v.ids[45] == 55171);
    assert(v.ids[56] == 55201);
    v.enter();
    d.coolant = 78;
    d.oil = 79;
    v.show(34000, d);
    d.coolant = 118;
    d.valid = SPORT_COOLANT;
    v.show(95000, d);
    assert(v.ids[45] == 55171 && v.ids[46] == 55182);
    d.valid |= SPORT_OIL;
    v.show(96000, d);
    assert(v.ids[46] == 55182);
}

#include "apps/engine-temperatures/page/test_hot_water.hpp"

int main() {
    assert(sport::channelCount == 2);
    const sport::Channel* c = sport::channels;
    assert(c[0].ecu == 0x12 && c[0].did == 0x580F && c[0].bytes == 1);
    assert(c[1].ecu == 0x18 && c[1].did == 0xDA12 && c[1].bytes == 2);
    engineFeed();
    diagnostics();
    ranges();
    warmUp();
    hotWater();
    puts("Temperatures screen passed");
}
