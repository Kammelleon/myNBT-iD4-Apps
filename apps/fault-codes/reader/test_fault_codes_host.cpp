// SPDX-License-Identifier: GPL-3.0-only
// host test of the fault memory request and reply
#include "apps/fault-codes/reader/fault_codes.hpp"
#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition) \
    do { if (!(condition)) { printf("FAIL line %d: %s\n", __LINE__, #condition); ++failures; } } while (0)

static std::vector<uint8_t> frame(unsigned ecu, const std::vector<uint8_t>& uds) {
    const uint8_t head[] = {0xF0, 0x63, 0x71, 0x01, 0x0F, 0x0B, (uint8_t)ecu, (uint8_t)(uds.size() >> 8),
                            (uint8_t)uds.size()};
    std::vector<uint8_t> out(head, head + sizeof head);
    out.insert(out.end(), uds.begin(), uds.end());
    return out;
}

static faults::Reply read(const std::vector<uint8_t>& bytes, unsigned ecu) {
    return faults::decode(bytes.data(), bytes.size(), ecu);
}

static void requestAsksForAllStatusBits() {
    const std::vector<uint8_t> bytes = faults::request(0x12);
    CHECK(bytes.size() == 12);
    CHECK(bytes[6] == 0x12);
    CHECK(bytes[9] == 0x19 && bytes[10] == 0x02 && bytes[11] == 0xFF);
}

static void listHoldsEveryFault() {
    const uint8_t uds[] = {0x59, 0x02, 0xFF, 0x48, 0x0D, 0x22, 0x09, 0x93, 0x1A, 0x04, 0x20};
    const faults::Reply reply = read(frame(0x12, std::vector<uint8_t>(uds, uds + sizeof uds)), 0x12);
    CHECK(reply.outcome == faults::kList);
    CHECK(reply.faults.size() == 2);
    CHECK(reply.faults[0].code == 0x480D22 && reply.faults[0].state == 0x09);
    CHECK(reply.faults[1].code == 0x931A04 && reply.faults[1].state == 0x20);
    CHECK(faults::active(reply.faults[0]));
    CHECK(!faults::active(reply.faults[1]));
}

static void emptyMemoryIsAnEmptyList() {
    const uint8_t uds[] = {0x59, 0x02, 0xFF};
    const faults::Reply reply = read(frame(0x12, std::vector<uint8_t>(uds, uds + sizeof uds)), 0x12);
    CHECK(reply.outcome == faults::kList && reply.faults.empty());
}

static void negativeAnswersKeepTheirReason() {
    const uint8_t no[] = {0x7F, 0x19, 0x31};
    const uint8_t wait[] = {0x7F, 0x19, 0x78};
    CHECK(read(frame(0x12, std::vector<uint8_t>(no, no + 3)), 0x12).outcome == faults::kRefused);
    CHECK(read(frame(0x12, std::vector<uint8_t>(no, no + 3)), 0x12).reason == 0x31);
    CHECK(read(frame(0x12, std::vector<uint8_t>(wait, wait + 3)), 0x12).outcome == faults::kPending);
}

static void headUnitRefusalIsNotAFaultList() {
    const uint8_t bytes[] = {0xF0, 0x63, 0x7F, 0x31, 0x22};
    CHECK(faults::decode(bytes, sizeof bytes, 0x12).outcome == faults::kHeadUnit);
    const uint8_t wait[] = {0xF0, 0x63, 0x7F, 0x31, 0x78};
    CHECK(faults::decode(wait, sizeof wait, 0x12).outcome == faults::kPending);
}

static void otherUnitsAndBadLengthsAreIgnoredOrMalformed() {
    const uint8_t uds[] = {0x59, 0x02, 0xFF, 0x48, 0x0D, 0x22, 0x09};
    const std::vector<uint8_t> good(uds, uds + sizeof uds);
    CHECK(read(frame(0x18, good), 0x12).outcome == faults::kNotOurs);
    std::vector<uint8_t> cut = frame(0x12, good);
    cut.pop_back();
    CHECK(read(cut, 0x12).outcome == faults::kNotOurs);
    const uint8_t odd[] = {0x59, 0x02, 0xFF, 0x48, 0x0D};
    CHECK(read(frame(0x12, std::vector<uint8_t>(odd, odd + sizeof odd)), 0x12).outcome == faults::kMalformed);
    const uint8_t other[] = {0x62, 0x42, 0x05, 0x00, 0x01};
    CHECK(read(frame(0x12, std::vector<uint8_t>(other, other + sizeof other)), 0x12).outcome == faults::kMalformed);
    CHECK(faults::decode(NULL, 0, 0x12).outcome == faults::kNotOurs);
}

int main() {
    requestAsksForAllStatusBits();
    listHoldsEveryFault();
    emptyMemoryIsAnEmptyList();
    negativeAnswersKeepTheirReason();
    headUnitRefusalIsNotAFaultList();
    otherUnitsAndBadLengthsAreIgnoredOrMalformed();
    if (failures) return 1;
    puts("fault codes: ok");
    return 0;
}
