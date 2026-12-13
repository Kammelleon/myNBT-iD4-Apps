// SPDX-License-Identifier: GPL-3.0-only
// keep accepted model selections across focus changes
#include "apps/boost-sport/page/page.hpp"
#include "apps/boost-sport/page/scales.hpp"

namespace sport_page {
static void configure(Scales& scales) {
    const int fd = open(SPORT_HOME "/scales.cfg", O_RDONLY | O_NONBLOCK);
    unsigned rpm = 0, nm = 0;
    if (fd >= 0) {
        char text[33];
        struct stat st;
        const ssize_t n = fstat(fd, &st) == 0 && S_ISREG(st.st_mode) ? read(fd, text, sizeof text) : -1;
        close(fd);
        if (n > 0 && n == st.st_size && sport_config::parse(text, size_t(n), rpm, nm) && scales.select(rpm, nm))
            return;
    }
    note("invalid or absent scales.cfg, using 8000 rpm 600 Nm");
    scales.select(8000, 600);
}

void Page::fail(const char* reason) {
    failed_ = true;
    shown_ = false;
    ++faults_;
    note(reason);
    clearRequests();
}

void Page::leave() {
    clearRequests();
    visitPending_ = started_ = false;
    finishDrawing();
}

void Page::finishDrawing() {
    if (!trial_ || imagePending_) return;
    endDrawing(install_, false);
    trial_ = false;
}

void Page::startVisit(uint64_t now) {
    blankTries_ = 0;
    if (!shown_ && !hasImage_) return;
    const Owner who = drawn_ ? ours : owner(install_);
    if (who == unknown) {
        fail("display guard unavailable");
        return;
    }
    if (!drawn_ && who == ours) {
        if (!beginDrawing()) {
            fail("display guard write failed");
            return;
        }
        trial_ = true;
    }
    started_ = true;
    configure(scales_);
    entered_ = now;
    memset(samples_, 0, sizeof samples_);
    for (int i = 0; i < 4; ++i) polls_[i].refresh();
    clearRequests();
    firstQuery_ = firstShown_ = readerAsked_ = 0;
    seen_ = permission_.mask = readerStarts_ = refused_ = 0;
}

// focus can change while the dispatcher waits for a model call to return
template<class Set> bool Page::apply(Set& images, const Set& target) {
    for (unsigned i = 0; i < sizeof target.ids / sizeof target.ids[0]; ++i) {
        if (images.ids[i] == target.ids[i]) continue;
        imagePending_ = true;
        hasImage_ = true;
        pthread_mutex_unlock(&lock_);
        const bool ok = updateModel(Set::start+i, bmw::ImageID(target.ids[i]));
        pthread_mutex_lock(&lock_);
        imagePending_ = false;
        images.ids[i] = ok ? target.ids[i] : 0;
        if (!started_) {
            finishDrawing();
            return true;
        }
        if (!ok) return false;
    }
    return true;
}

template bool Page::apply(Models&, const Models&);
template bool Page::apply(Timer&, const Timer&);

bool Page::blank() {
    ++blankTries_;
    Models empty;
    empty.select(SportData(), scales_);
    Timer reset;
    reset.select(AccelerationState(), SportData());
    const bool ok = apply(images_, empty) && (!started_ || apply(timerImages_, reset));
    if (started_ && ok) hasImage_ = false;
    return ok;
}
}
