// SPDX-License-Identifier: GPL-3.0-only
// exercise temperature and RPM parsing and the gauge reading rules
#include "apps/engine-temperatures/page/temperature_parser.hpp"
#include <assert.h>

using namespace temperatures;

static void check(const char* json, int coolant = missing, int oil = missing) {
    const Readings pair = parse(json);
    assert(pair.coolant == coolant && pair.oil == oil);
    unsigned short wide[256] = {};
    for (unsigned i = 0; json[i]; ++i) wide[i] = json[i];
    const Readings utf16 = parse(wide);
    assert(utf16.coolant == coolant && utf16.oil == oil);
}

static void parserRules() {
    check("{\"temperature\":{\"engine\":40,\"oil\":35}}", 40, 35);
    check("{\"temperature\":{\"engine\":95,\"oil\":105}}", 95, 105);
    check(" { \"temperature\" : { \"oil\" : 140, \"engine\":118 } } \n", 118, 140);
    check("{\"temperature\":{\"engine\":-40,\"oil\":0}}", -40, 0);
    check("{\"temperature\":{\"engine\":-48,\"oil\":96}}", missing, 96);
    check("{\"temperature\":{\"engine\":-1,\"oil\":207}}", -1);
    check("{\"temperature\":{\"engine\":null,\"oil\":105}}", missing, 105);
    check("{\"temperature\":{\"engine\":92}}", 92);
    check("{\"temperature\":{\"oil\":160}}", missing, 160);
    check("{\"temperature\":{\"engine\":-41,\"oil\":201}}");
    check("{\"temperature\":{\"engine\":99,\"engine\":95}}");
    check("{\"temperature\":{\"engine\":9.5}}");
    check("{\"temperature\":{\"oil\":012}}");
    check("{\"temperature\":{\"oil\":-}}");
    check("{\"temperature\":{\"oil\":12345678901234567890}}");
    check("{\"temperature\":{\"oil\":105}}x");
    check("{\"temperature\":{\"oil\":105}");
    check("{\"temperature\":{\"oil\":\"105\"}}");
    check("{\"error\":400}");
    check("");
    assert(parse(static_cast<const unsigned short*>(0)).oil == missing);
    assert(parseRpm(" { \"RPMSpeed\" : 720 } ") == 720);
    assert(parseRpm("{\"RPMSpeed\":0}") == 0);
    assert(parseRpm("{\"RPMSpeed\":null}") == missing);
    assert(parseRpm("{\"RPMSpeed\":-1}") == missing);
    assert(parseRpm("{\"RPMSpeed\":9001}") == missing);
    assert(parseRpm("{\"RPMSpeed\":1.5}") == missing);
    assert(parseRpm("{\"RPMSpeed\":720}x") == missing);
    const unsigned short rpm[] = {'{', '"', 'R', 'P', 'M', 'S', 'p', 'e', 'e', 'd', '"', ':', '7', '}', 0};
    assert(parseRpm(rpm) == 7);
}

static void gaugeRules() {
    assert(requestDue(100, 0, 0));
    assert(!requestDue(7600, 0, 101));
    assert(requestDue(7600, 100, 0));
    assert(!requestDue(7600, 200, 100));
    assert(!requestDue(10, 100, 0));
    assert(askDue(100, 0, 0, false));
    assert(!askDue(10100, 0, 100, true));
    assert(askDue(15100, 0, 100, true));
    assert(!askDue(7000, 0, 100, false));
    Sample sample;
    assert(sample.at(0).coolant == missing);
    sample.received = 100;
    sample.values = parse("{\"temperature\":{\"engine\":95,\"oil\":105}}");
    assert(sample.at(99).oil == missing);
    assert(sample.at(100).coolant == 95);
    assert(sample.at(100 + expiry_ms - 1).oil == 105);
    assert(sample.at(100 + expiry_ms).oil == missing);
    assert(image(56000, missing) == 56000);
    assert(image(56000, -40) == 56001);
    assert(image(56000, 95) == 56096);
    assert(image(56200, 105) == 56306);
    assert(image(56200, 200) == 56361);
}

int main() {
    parserRules();
    gaugeRules();
}
