// SPDX-License-Identifier: GPL-3.0-only
// record replacement, heartbeat and command line checks
#include "apps/engine-temperatures/gearbox/gearbox.h"
#include "apps/engine-temperatures/gearbox/heartbeat.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utime.h>

using namespace gearbox;

namespace {
void contents(FILE* file, const char* expected) {
    char text[160];
    assert(file);
    const size_t size = fread(text, 1, sizeof text - 1, file);
    text[size] = 0;
    assert(feof(file) && !strcmp(text, expected));
    assert(fclose(file) == 0);
}

void testRecord() {
    const char* path = "gearbox.record";
    Record record = {Waiting, 0, -1, -1, "probe"};
    const char* waiting = "nbt-gearbox 1\nstate=waiting\nraw=-\nage_ms=-1\nreason=probe\npid=42\n";
    assert(writeRecord(path, record, 42));
    FILE* old = fopen(path, "r");
    record = Record{Value, 26, 0x4A, 0, "ok"};
    assert(writeRecord(path, record, 42));
    contents(old, waiting);
    contents(fopen(path, "r"), "nbt-gearbox 1\nstate=value\ncelsius=26\nraw=004A\nage_ms=0\nreason=ok\npid=42\n");
    record = Record{Stale, 26, 0x4A, 7000, "timeout"};
    assert(writeRecord(path, record, 42));
    contents(fopen(path, "r"),
             "nbt-gearbox 1\nstate=stale\ncelsius=26\nraw=004A\nage_ms=7000\nreason=timeout\npid=42\n");
    record = Record{Invalid, 26, 0xFFFF, 7000, "raw-FFFF"};
    assert(writeRecord(path, record, 42));
    contents(fopen(path, "r"), "nbt-gearbox 1\nstate=invalid\nraw=FFFF\nage_ms=7000\nreason=raw-FFFF\npid=42\n");
    record = Record{Unavailable, 26, -1, 9000, "outer-25"};
    assert(writeRecord(path, record, 42));
    contents(fopen(path, "r"), "nbt-gearbox 1\nstate=unavailable\nraw=-\nage_ms=9000\nreason=outer-25\npid=42\n");
    assert(!writeRecord("missing-directory/gearbox.record", record, 42));
    assert(unlink(path) == 0);
}

void testHeartbeat() {
    const char* path = "gearbox.control";
    Heartbeat absent(NULL, 1000), watched(path, 1000);
    assert(absent.idleMs(31000) == 30000 && watched.idleMs(2000) == 1000);
    FILE* file = fopen(path, "w");
    assert(file && fclose(file) == 0);
    assert(watched.idleMs(10000) <= 1000);
    assert(watched.idleMs(20000) >= 10000);
    struct utimbuf change = {1, 1};
    assert(utime(path, &change) == 0);
    assert(watched.idleMs(20001) >= 30000);
    assert(utime(path, NULL) == 0);
    assert(watched.idleMs(20002) <= 1000);
    assert(unlink(path) == 0 && watched.idleMs(50002) >= 30000);
}

bool parsePeriod(char* period) {
    char program[] = "nbt_gearbox", flag[] = "--period", output[] = "sample";
    char* args[] = {program, flag, period, output};
    Options options;
    return parse(4, args, options);
}

void testOptions() {
    char program[] = "nbt_gearbox", output[] = "sample", verbose[] = "--verbose", control[] = "--control";
    char idle[] = "--idle-exit", seconds[] = "15", path[] = "heartbeat";
    char* defaults[] = {program, output};
    Options options;
    assert(parse(2, defaults, options));
    assert(options.period_ms == 5000 && options.idle_s == 30 && !options.verbose && !options.control);
    char* args[] = {program, verbose, control, path, idle, seconds, output};
    options = Options();
    assert(parse(7, args, options));
    assert(options.verbose && options.idle_s == 15 && !strcmp(options.control, path));
    char min[] = "2000", max[] = "60000", low[] = "1999", high[] = "60001", bad[] = "5000ms";
    assert(parsePeriod(min) && parsePeriod(max));
    assert(!parsePeriod(low) && !parsePeriod(high) && !parsePeriod(bad));
}
}

int main() {
    testRecord();
    testHeartbeat();
    testOptions();
    puts("gearbox atomic RAM records, heartbeat and arguments passed");
}
