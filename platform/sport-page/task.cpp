// SPDX-License-Identifier: GPL-3.0-only
// the driver's presses and the one program of a screen that takes the diagnostic tunnel over from the reader
#include "platform/sport-page/page.hpp"
#include "platform/sport-page/launch.hpp"
#include "platform/sport-page/cds.hpp"

namespace sport_page {
namespace {
// the head unit waits three seconds for an answer, and the reader five more, so that a late one meets nobody
const unsigned handover_ms = 9000;
// how long a start waits for iDrive to show the popup that tells of it
const unsigned popup_ms = 1000;
// includes the write window, pending replies, verification and the tunnel's quiet period
const unsigned task_ms = 20000;
}

void Page::configurePresses() {
    for (unsigned i = 0; i < screen_.presses() && i < max_presses; ++i) {
        presses_[i].page = this;
        presses_[i].index = i;
        const bmw::FocusHandler press = {&presses_[i], pressed};
        addHandler(screen_.firstPress() + i, press);
    }
    configurePopups();
}

// iDrive ticks a pressed radio button by itself, so the page's own ticks are sent again
bool Page::pressed(void* object, const bmw::Parcel&) {
    const Press& press = *static_cast<Press*>(object);
    Page& p = *press.page;
    // the moment of the press, not the one the lock comes free
    const uint64_t now = page_runtime::now_ms();
    pthread_mutex_lock(&p.lock_);
    const bool live = now && p.shown_ && p.started_ && !p.closing_ && !p.failed_;
    if (live) p.screen_.press(press.index, now);
    p.checkTask();
    ++p.pressesSeen_;
    for (unsigned i = 0; i < max_ticks; ++i) p.ticks_[i] = 0;
    // a page that stopped sends nothing by itself any more
    const bool untick = p.failed_ && p.firstShown_ && !p.closing_;
    pthread_mutex_unlock(&p.lock_);
    for (unsigned i = 0; untick && i < p.screen_.ticks(); ++i) p.updateModel(p.screen_.firstTick() + i, false);
    return live;
}

// under the page lock; true while the reader must stay quiet
bool Page::runTask(uint64_t now) {
    if (taskPhase_ == no_task) {
        // a program asked to stop can still hold the tunnel
        if (alive(task_)) {
            if (screen_.task(now)) endTask(now, "task given up, previous program busy", false);
            return true;
        }
        task_ = 0;
        // a popup that does not show can mean that the page was left a moment ago
        if (popup_.open && !popup_.shown && recent(now, popup_.since, popup_ms)) return false;
        taskArgs_ = screen_.task(now);
        if (!taskArgs_) return false;
        taskPhase_ = handing_over;
        taskSince_ = now;
        if (alive(reader_)) end(reader_);
    }
    if (taskPhase_ == handing_over) {
        const bool late = !recent(now, taskSince_, handover_ms);
        if (screen_.cancelTask()) return endTask(now, "task cancelled", false);
        if (late) return endTask(now, "task given up, reader busy", false);
        if (alive(reader_)) return true;
        screen_.taskStarts(now);
        taskSince_ = now;
        watch_.call("task start", 0);
        task_ = launch(taskArgs_);
        watch_.returned();
        if (task_ < 1) return endTask(now, "task not started", false);
        note("task started");
        taskPhase_ = task_runs;
    }
    if (!alive(task_)) return endTask(now, "task ended", true);
    if (!recent(now, taskSince_, task_ms)) {
        end(task_);
        return endTask(now, "task timed out", false);
    }
    checkTask();
    return true;
}

void Page::checkTask() {
    if (taskPhase_ == task_runs && screen_.cancelTask()) end(task_);
}

// The first reply after a timeout or a new visit is not shown, because nobody knows which question it answers. That the
// car rolls still counts, and at once, because the program may be about to send.
void Page::watchMotion(const char* text, uint64_t now) {
    Sample heard[5] = {};
    cds::accept(speed, text, heard, now);
    if (!heard[speed].stamp || heard[speed].value <= 0) return;
    screen_.moves(now);
    checkTask();
}

// keep the PID after a timeout so the reader waits for the program to leave
bool Page::endTask(uint64_t now, const char* why, bool ran) {
    const bool timedOut = !ran && taskPhase_ == task_runs;
    taskPhase_ = no_task;
    if (ran) task_ = 0;
    readerStarts_ = 0;
    readerAsked_ = 0;
    didVisit_ = DidVisit();
    entered_ = now;
    note(why);
    if (timedOut) screen_.taskTimedOut(now);
    else screen_.taskEnded(now, ran);
    return true;
}

// the visit is over: a program that has not started never does, and a running one is asked to stop
void Page::dropTask() {
    if (taskPhase_ == task_runs) {
        end(task_);
        screen_.taskInterrupted();
    }
    taskPhase_ = no_task;
}
}
