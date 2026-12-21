// SPDX-License-Identifier: GPL-3.0-only
// a screen with two popups and a program, for the popup test
#ifndef PLATFORM_SPORT_PAGE_TEST_POPUP_PANEL_HOST_HPP
#define PLATFORM_SPORT_PAGE_TEST_POPUP_PANEL_HOST_HPP
#include "platform/sport-page/screen.hpp"

namespace sport_page {
struct Panel : Screen {
    unsigned want, closed, visits, ready;
    unsigned readings() const { return 0; }
    unsigned first() const { return 32; }
    unsigned count() const { return 1; }
    unsigned image;
    void select(const SportData&, unsigned* ids) { ids[0] = image; }
    void blank(unsigned* ids) { ids[0] = 1; }
    void enter() { ++visits; }
    unsigned firstPopup() const { return 50; }
    unsigned popups() const { return 2; }
    unsigned popup() const { return want; }
    unsigned firstButton(unsigned i) const { return i ? 0 : 57; }
    void popupReady(unsigned i, uint64_t) { ready = i + 1; }
    void popupClosed(unsigned i) { closed = i + 1, want = next; }
    unsigned next;
    bool go;
    const char* const* task(uint64_t) {
        static const char* const args[] = {"program", 0};
        const bool now = go;
        go = false;
        return now ? args : 0;
    }
};
}
#endif
