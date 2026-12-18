// SPDX-License-Identifier: GPL-3.0-only
// host test of the sweep over the control units and of the record it publishes
#include "apps/fault-codes/reader/sweep.hpp"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <string>

using namespace faults;

struct Script {
    unsigned asked[8], count;
    Reply answers[8];

    Script() : count(0) {}
    Reply operator()(unsigned ecu) {
        asked[count] = ecu;
        return answers[count++];
    }
};

static Reply list(unsigned codes, unsigned base) {
    Reply r(kList);
    for (unsigned i = 0; i < codes; ++i) {
        const Fault f = {base + i, 0x09};
        r.faults.push_back(f);
    }
    return r;
}

static std::string read(const char* path) {
    char text[kRecordBytes] = "";
    FILE* f = fopen(path, "r");
    if (f) {
        const size_t n = fread(text, 1, sizeof text - 1, f);
        text[n] = 0;
        fclose(f);
    }
    return text;
}

// the record without its header
static std::string lines(const char* path) {
    const std::string text = read(path);
    const size_t header = text.find('\n');
    return header == std::string::npos ? "" : text.substr(header + 1);
}

// the lines of the record that start with the letter (units) or do not (faults)
static std::string only(const char* path, bool units) {
    std::string out, text = lines(path);
    for (size_t at = 0; at < text.size();) {
        const size_t end = text.find('\n', at) + 1;
        if ((text[at] == 'U') == units) out += text.substr(at, end - at);
        at = end;
    }
    return out;
}

static std::string unitLines(const char* path) { return only(path, true); }
static std::string faultLines(const char* path) { return only(path, false); }

static void theRecordHoldsEveryAnsweringUnit(const char* path) {
    Script script;
    script.answers[0] = list(2, 0x480D22);
    script.answers[1] = Reply(kTimeout);
    script.answers[2] = list(0, 0);
    const unsigned units[] = {0x12, 0x18, 0x29};
    assert(sweep(script, units, 3, path, stderr) == kDone && script.count == 3);
    assert(!strncmp(read(path).c_str(), "T2 ", 3));
    assert(unitLines(path) == "U 12 A\nU 18 N\nU 29 A\n");
    assert(faultLines(path) == "12 480D22 09\n12 480D23 09\n");
}

static void aRefusingOrOddUnitDoesNotEndTheSweep(const char* path) {
    remove(path);
    Script script;
    script.answers[0] = Reply(kHeadUnit);
    script.answers[1] = Reply(kRefused);
    script.answers[2] = Reply(kMalformed);
    script.answers[3] = list(1, 0x5E0001);
    const unsigned units[] = {1, 2, 3, 4};
    assert(sweep(script, units, 4, path, stderr) == kDone && script.count == 4);
    assert(unitLines(path) == "U 01 N\nU 02 N\nU 03 N\nU 04 A\n" && faultLines(path) == "04 5E0001 09\n");
}

static void aLostLinkEndsItAndTheUnitsNotReachedDoNotAnswer(const char* path) {
    remove(path);
    Script script;
    script.answers[0] = Reply(kTimeout);
    script.answers[1] = Reply(kLink);
    const unsigned units[] = {1, 2, 3};
    assert(sweep(script, units, 3, path, stderr) == kLinkLost && script.count == 2);
    assert(unitLines(path) == "U 01 N\nU 02 N\nU 03 N\n" && faultLines(path).empty());
}

static void noTunnelMeansNoUnitAnswers(const char* path) {
    remove(path);
    const unsigned units[] = {0x12, 0x18, 0x29};
    assert(giveUp(units, 3, path) == kDone);
    assert(unitLines(path) == "U 12 N\nU 18 N\nU 29 N\n" && faultLines(path).empty());
    assert(giveUp(units, 3, "/nonexistent-folder/record") == kNotWritten);
}

static void aUnitThatAnswersWithNothingIsListed(const char* path) {
    remove(path);
    Script script;
    script.answers[0] = list(0, 0);
    const unsigned units[] = {0x12};
    assert(sweep(script, units, 1, path, stderr) == kDone);
    assert(unitLines(path) == "U 12 A\n" && faultLines(path).empty());
}

static void theListStopsAtTheLimitOfThePage(const char* path) {
    Script script;
    script.answers[0] = list(70, 1);
    const unsigned units[] = {0x12};
    assert(sweep(script, units, 1, path, stderr) == kDone);
    const std::string text = faultLines(path);
    assert(text.size() == 13 * kMaxFaults && text.substr(0, 13) == "12 000001 09\n");
    assert(unitLines(path) == "U 12 A\n" && read(path).size() < kRecordBytes);
}

static void anUnwritablePathIsReported() {
    Script script;
    script.answers[0] = list(1, 1);
    const unsigned units[] = {0x12};
    assert(sweep(script, units, 1, "/nonexistent-folder/record", stderr) == kNotWritten);
}

int main() {
    char name[] = "/tmp/fault_sweep_XXXXXX";
    const int fd = mkstemp(name);
    assert(fd >= 0);
    close(fd);
    theRecordHoldsEveryAnsweringUnit(name);
    aRefusingOrOddUnitDoesNotEndTheSweep(name);
    aLostLinkEndsItAndTheUnitsNotReachedDoNotAnswer(name);
    noTunnelMeansNoUnitAnswers(name);
    aUnitThatAnswersWithNothingIsListed(name);
    theListStopsAtTheLimitOfThePage(name);
    anUnwritablePathIsReported();
    remove(name);
    char temporary[64];
    snprintf(temporary, sizeof temporary, "%s.new", name);
    remove(temporary);
    puts("fault sweep: ok");
    return 0;
}
