// SPDX-License-Identifier: GPL-3.0-only
// arm diagnostics only after the HMI has accepted the first panel
#include "apps/boost-sport/page/page.hpp"
#include "apps/boost-sport/page/launch.hpp"
#include "apps/boost-sport/page/measurements.hpp"
#include "apps/boost-sport/page/image.hpp"

namespace sport_page {
namespace {
const unsigned panel_starts = 2, reader_starts = 6, reader_retry_ms = 6500;
}

void Page::writePermission() {
    char line[40];
    const int size = permission_.format(line, sizeof line);
    if (size <= 0 || size >= int(sizeof line) || !publish(RAM3_SPORT_WANT, RAM3_SPORT_WANT ".tmp", line, size)) {
        permission_.mask = 0;
        unlink(RAM3_SPORT_WANT);
    }
}

// Another page's reader may hold the tunnel for a while after its page closed, so the start repeats.
void Page::requestReader(uint64_t now, unsigned mask) {
    const bool running = alive(reader_);
    if (!running && reader_ > 1) {
        char line[128];
        if (readRecord(line)) refused_ |= refusedField(line, now, entered_);
        if (readerStarts_ >= reader_starts) note("diagnostic reader stopped, CDS only until next entry");
        reader_ = 0;
    }
    mask &= ~refused_;
    if (!running && readerStarts_ >= reader_starts) mask = 0;
    if (!mask && !permission_.mask) return;
    permission_.stamp = now;
    permission_.mask = mask;
    writePermission();
    if (!permission_.mask || running || (readerStarts_ && recent(now, readerAsked_, reader_retry_ms))) return;
    ++readerStarts_;
    readerAsked_ = now;
    reader_ = launch(false);
    if (reader_ < 1) note("diagnostic reader unavailable");
}

bool Page::update(uint64_t now) {
    Sample did[5] = {};
    char line[128];
    if (permission_.mask && alive(reader_) && readRecord(line)) mergeRecord(line, did, now, entered_);
    const Request input = {now, unsigned(getpid()), generation_, liveValues(samples_, did, now)};
    if (!publish(RAM3_SPORT_INPUT, RAM3_SPORT_INPUT ".tmp", &input, sizeof input)) return false;
    if (!alive(panel_)) {
        // an idle painter may leave while the page returns
        if (panelStarts_ >= panel_starts) return false;
        ++panelStarts_;
        // a new painter counts its frames from one again, and the display proof waits for its first one
        sequence_ = 0;
        firstShown_ = 0;
        // a frame of the old painter that stayed would pass for the first one of the new painter
        if (unlink(RAM3_SPORT_FRAME) != 0 && errno != ENOENT) return false;
        panel_ = launch(true);
        lastFrame_ = now;
        if (!alive(panel_)) return false;
    }
    Response header;
    const int result = receiveImage(header, png_, generation_, sequence_, now);
    if (result < 0 || !recent(now, lastFrame_, sequence_ ? 2200 : 5000)) return false;
    if (result) lastFrame_ = header.stamp;
    const bool updated = result != 2 || frame(header, now);
    if (stopForBudget() || !started_ || !shown_) return true;
    if (!updated) return false;
    if (trial_ && firstShown_ && now - firstShown_ >= SPORT_DRAW_PROOF_MS) {
        trial_ = false;
        drawn_ = endDrawing(install_, true);
        note(drawn_ ? "image updates stable" : "image stability proof not written");
    }
    const bool ready = sequence_ && recent(now, lastFrame_, 1400) && alive(panel_);
    requestReader(now, ready ? demandMask(samples_, now, firstQuery_) : 0);
    return true;
}

void Page::dispatch(unsigned slot) {
    pthread_mutex_lock(&lock_);
    queued_ &= ~slot;
    if (closing_ || !(live_ & slot)) {
        pthread_mutex_unlock(&lock_);
        return;
    }
    live_ = 0;
    ++timer_;
    uint64_t now = page_runtime::now_ms();
    const bool entering = visitPending_;
    visitPending_ = false;
    if (entering && !stopForBudget()) {
        startVisit(now);
        now = page_runtime::now_ms();
    }
    if (!stopForBudget() && shown_ && started_ && (!now || !update(now))) fail("panel or heartbeat failed");
    if (started_ && failed_ && hasImage_ && !budgetNoted_ && blankTries_ < 3 && (!entering || !blankTries_))
        blank();
    stopForBudget();
    const bool retry = started_ && failed_ && hasImage_ && !budgetNoted_ && blankTries_ < 3;
    pending_ = !closing_ && (visitPending_ || shown_ || retry) && wakeup_.arm(150, ++timer_);
    if (shown_ && started_ && !pending_) {
        fail("refresh timer failed");
        if (hasImage_) blank();
        stopForBudget();
    }
    if (!shown_ && (!retry || !pending_)) finishDrawing();
    const bool query = shown_ && pending_ && started_ && !recent(now, created_, 3000);
    if (query && !firstQuery_) firstQuery_ = now;
    pthread_mutex_unlock(&lock_);
    if (query) subscribe();
    if (query) requestCurrent();
}
}
