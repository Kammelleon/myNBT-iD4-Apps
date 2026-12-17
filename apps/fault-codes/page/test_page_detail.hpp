// SPDX-License-Identifier: GPL-3.0-only
// detail selection, reread and head unit clear in the page fixture
#ifndef APPS_FAULT_CODES_PAGE_TEST_PAGE_DETAIL_HPP
#define APPS_FAULT_CODES_PAGE_TEST_PAGE_DETAIL_HPP

static void headDetails() {
    bmw::focus(home);
    bmw::press(read_action);
    fixture::result_text = "fault-codes 1\nop 6 read all\nunit 12 ok 3 -\n"
                           "fault 12 120308 01 A\nfault 12 13A901 04 B\nfault 12 2A2F00 08 C\n"
                           "unit 63 ok 2 -\nfault 63 B70001 08 Display signal missing\n"
                           "fault 63 B70002 01 Audio amplifier output signal outside the expected range\nend done\n";
    fixture::tick();
    bmw::focus(115);
    assert(visible(115, 0) && visible(115, 1) && !visible(115, 2));
    bmw::press(detail_action);
    assert(text(detail, 0) == "B70001" && text(detail, 1) == "Head unit");
    assert(visible(detail, 2) && text(detail, 2) == "Display signal missing");
    assert(visible(detail, 7) && text(detail, 7) == "Confirmed: Yes");
    bmw::focus(detail);
    bmw::focus(115);
    bmw::press(detail_action + 1);
    bmw::focus(115, false);
    bmw::focus(detail);
    assert(text(detail, 0) == "B70002" && text(detail, 5) == "Test failed now: Yes");
    assert(text(detail, 2) == "Audio amplifier output signal");
    assert(text(detail, 3) == "outside the expected range");
}

static void staleDetail() {
    bmw::focus(115);
    bmw::press(read_again_action);
    bmw::focus(detail);
    assert(text(detail, 0) == "Fault unavailable");
    fixture::result_text = "fault-codes 1\nop 7 read all\nunit 12 ok 0 -\nunit 63 ok 2 -\n"
                           "fault 63 B70003 08 A\nfault 63 B70004 01 B\nend done\n";
    fixture::tick();
    assert(text(detail, 0) == "Fault unavailable");
    for (unsigned i = 2; i < 10; ++i) assert(!visible(detail, i) && text(detail, i).empty());
    bmw::focus(115);
    bmw::press(detail_action + 1);
    assert(text(detail, 0) == "B70004");
}

static void clearHead() {
    fixture::advanceTo(fixture::elapsed() + 60000);
    stationary();
    bmw::focus(confirm_base + head);
    bmw::press(clear_action + head);
    bmw::focus(result_base + head);
    assert(fixture::clears == 2);
    fixture::result_text = "fault-codes 1\nop 8 clear 63\nclear 63 cleared\nunit 63 ok 0 -\nend done\n";
    fixture::tick();
    assert(text(result_base + head, 0) == "Fault memory cleared." && text(result_base + head, 1) == "no faults");
    bmw::focus(result_base + head, false);
    bmw::focus(result_base + head);
    assert(fixture::clears == 2);
}

static void sharedDetails() {
    std::string units;
    for (unsigned i = 0; i < all; ++i) {
        units += std::string("unit ") + unitCode(Unit(i)) + " ok 64 -\n";
        for (unsigned index = 0; index < 64; ++index) {
            char fault[48];
            snprintf(fault, sizeof fault, "fault %s %06X 04 \n", unitCode(Unit(i)), 0xA00000 + (i << 12) + index);
            units += fault;
        }
    }
    bmw::focus(home);
    bmw::press(read_action);
    const std::string records = "fault-codes 1\nop 9 read all\n" + units + "end done\n";
    fixture::result_text = records.c_str();
    fixture::tick();
    for (unsigned i = 0; i < all; ++i) {
        for (unsigned page = 0; page < page_count; ++page) {
            const unsigned origin = unitPage(Unit(i), page);
            bmw::focus(origin);
            for (unsigned slot = 0; slot < page_size && page * page_size + slot < fault_limit; ++slot) {
                const std::string code = text(origin, slot).substr(0, 6);
                bmw::press(detail_action + slot);
                assert(text(detail, 0) == code);
                bmw::focus(origin, false);
                bmw::focus(detail);
                assert(text(detail, 0) == code && text(detail, 1) == unitName(Unit(i)));
                bmw::models.erase(model(origin, slot));
                bmw::focus(detail, false);
                bmw::focus(origin);
                assert(text(origin, slot).substr(0, 6) == code);
            }
        }
    }
}

#endif
