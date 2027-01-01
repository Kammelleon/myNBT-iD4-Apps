// SPDX-License-Identifier: GPL-3.0-only
// what one app shows on a Sport page; the page calls it under its lock
#ifndef PLATFORM_SPORT_PAGE_SCREEN_HPP
#define PLATFORM_SPORT_PAGE_SCREEN_HPP
#include "platform/sport-page/units.hpp"
#include "platform/sport-reader/sport-reader.h"
#include <stdint.h>

namespace bmw {
class PluginApp;
}

namespace sport_page {
enum { max_images = 60, max_feeds = 8, max_texts = 40, max_ticks = 4, max_presses = 12, max_popups = 3 };
enum { max_parts = 4 };
enum { text_size = 48, word_size = 16 };

struct Feed {
    const char* property;
    unsigned interval_ms, quiet_ms;
    bool log_text;
};

class Screen {
public:
    // the image models from first() on, at most max_images of them
    virtual unsigned first() const = 0;
    virtual unsigned count() const = 0;
    virtual void select(const SportData&, unsigned* ids) = 0;
    // the images of an empty page, which the description installs
    virtual void blank(unsigned* ids) = 0;
    virtual unsigned readings() const { return SPORT_ALL; }
    virtual const Feed* feed(unsigned) const { return 0; }
    virtual void deliver(unsigned, const char*, uint64_t) {}
    virtual unsigned wantedDids(uint64_t) const { return 0; }
    virtual void didReply(unsigned, unsigned, uint64_t) {}
    virtual void didRefused(unsigned) {}
    virtual void enter() {}
    // a short program in the app's folder that the page starts once per visit, after the first panel
    virtual const char* program() const { return 0; }
    virtual void speed(uint64_t, int, bool) {}
    // any report of a rolling car, also one that comes too late to be shown as the speed
    virtual void moves(uint64_t) {}
    virtual void expire(uint64_t) {}
    // a screen that times a run asks CDS for a steady speed more often
    virtual bool timing() const { return false; }
    // a reader table of rpm, speed, coolant and oil, which fills CDS gaps once an install wrote its channels file
    virtual bool dmeFallback() const { return false; }
    // the units to show from the next select on; a screen starts with metric_units()
    virtual void units(const units::Choice&) {}
    // labels and radio button ticks that iDrive draws itself, as select() or blank() left them
    virtual unsigned firstText() const { return 0; }
    virtual unsigned texts() const { return 0; }
    virtual const char* text(unsigned) const { return ""; }
    virtual unsigned firstTick() const { return 0; }
    virtual unsigned ticks() const { return 0; }
    virtual bool tick(unsigned) const { return false; }
    // components from firstPart() on that come and go; a hidden one is out of the knob's way
    virtual unsigned firstPart() const { return 0; }
    virtual unsigned parts() const { return 0; }
    virtual bool part(unsigned) const { return true; }
    // counts the pictures that the page drew itself, 0 before the first; showPicture() sends the last one to iDrive
    virtual unsigned picture() const { return 0; }
    virtual void showPicture(bmw::PluginApp&) {}
    // iDrive has taken all of the last select(); a focusEvent to send then, to put the knob on what a press brought up
    virtual unsigned drawn() { return 0; }
    // the raActions of buttons the driver can press, from firstPress() on
    virtual unsigned firstPress() const { return 0; }
    virtual unsigned presses() const { return 0; }
    virtual void press(unsigned, uint64_t) {}
    // popupEvents from firstPopup() on, then as many states of theirs; popup() is the one to show, counted from 1
    virtual unsigned firstPopup() const { return 0; }
    virtual unsigned popups() const { return 0; }
    virtual unsigned popup() const { return 0; }
    // the focusEvent of a popup's first button, sent once it is open
    virtual unsigned firstButton(unsigned) const { return 0; }
    // it is open and the knob stands where it should
    virtual void popupReady(unsigned, uint64_t) {}
    // the driver or iDrive closed it
    virtual void popupClosed(unsigned) {}
    // the path and arguments, once, of a program that takes the tunnel over from the reader until it ends
    virtual const char* const* task(uint64_t) { return 0; }
    // the tunnel is free and the program starts with the arguments as they are after this
    virtual void taskStarts(uint64_t) {}
    virtual bool cancelTask() const { return false; }
    // a timeout may follow a write, unlike a failure to start
    virtual void taskEnded(uint64_t, bool ran) { (void)ran; }
    virtual void taskTimedOut(uint64_t now) { taskEnded(now, false); }
    virtual void taskInterrupted() {}
    // how long the program may take; the default includes the write window, pending replies, verification and the
    // tunnel's quiet period
    virtual unsigned taskMs() const { return 20000; }

protected:
    ~Screen() {}
};

// copies the ids of a selected image set for the page
template<class Set> void copy(const Set& set, unsigned* ids) {
    for (unsigned i = 0; i < sizeof set.ids / sizeof set.ids[0]; ++i) ids[i] = set.ids[i];
}
}
#endif
