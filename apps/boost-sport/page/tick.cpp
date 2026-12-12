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
    if (!running && readerStarts_ >= reader_starts) {
        if (reader_ > 1) note("diagnostic reader stopped, CDS only until next entry");
        reader_ = 0;
        mask = 0;
    }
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
    if (permission_.mask && alive(reader_)) readRecord(did, now, entered_);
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
    if (result == 2) {
        const bool first = !sequence_;
        const unsigned epoch = generation_;
        hasImage_ = true;
        blankTries_ = 0;
        pthread_mutex_unlock(&lock_);
        const bool sent = show(this, png_, header.bytes);
        pthread_mutex_lock(&lock_);
        if (!shown_ || !started_ || failed_ || closing_ || generation_ != epoch) return true;
        now = page_runtime::now_ms();
        if (!sent || !now) return false;
        sequence_ = header.sequence;
        if (first) firstShown_ = now;
        if (first) note("image accepted");
    }
    if (trial_ && firstShown_ && now - firstShown_ >= SPORT_DRAW_PROOF_MS) {
        trial_ = false;
        drawn_ = endDrawing(install_, true);
        note(drawn_ ? "display proven" : "display proof not written");
    }
    const bool ready = sequence_ && recent(now, lastFrame_, 1400) && alive(panel_);
    requestReader(now, ready ? demandMask(samples_, now, firstQuery_) : 0);
    return true;
}

// Only the dispatcher changes the image. Focus can change while updateModel runs.
void Page::blank() {
    if (!hasImage_ || closing_ || blankTries_ >= 3) return;
    ++blankTries_;
    pthread_mutex_unlock(&lock_);
    const bool ok = clearImage(this);
    pthread_mutex_lock(&lock_);
    hasImage_ = !ok;
    if (!ok && !failed_ && !closing_) fail("image clear failed");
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
    const bool clearing = !started_ && hasImage_;
    if (clearing) blank();
    const uint64_t now = page_runtime::now_ms();
    if (shown_ && !closing_ && !started_) {
        started_ = true;
        ++generation_;
        entered_ = lastFrame_ = now;
        memset(samples_, 0, sizeof samples_);
        for (int i = 0; i < 4; ++i) polls_[i].refresh();
        clearRequests();
        firstQuery_ = firstShown_ = readerAsked_ = 0;
        seen_ = permission_.mask = sequence_ = panelStarts_ = readerStarts_ = 0;
        unlink(RAM3_SPORT_FRAME);
        // only the first display is guarded on flash, until one visit has drawn for a while
        const Owner who = drawn_ ? ours : owner(install_);
        trial_ = !drawn_ && who == ours;
        if (!drawn_ && who == unknown) fail("display guard unavailable");
        else if (trial_ && !beginDrawing()) fail("display guard write failed");
    }
    if (shown_ && !closing_ && (!now || !update(now))) fail("panel or heartbeat failed");
    if ((!shown_ || !started_) && !clearing) blank();
    const bool retry = hasImage_ && failed_ && blankTries_ < 3;
    pending_ = !closing_ && (shown_ || retry) && wakeup_.arm(150, ++timer_);
    if (shown_ && !closing_ && !pending_) {
        fail("refresh timer failed");
        blank();
    }
    const bool query = shown_ && pending_ && started_ && !recent(now, created_, 3000);
    if (query && !firstQuery_) firstQuery_ = now;
    pthread_mutex_unlock(&lock_);
    if (query) subscribe();
    if (query) requestCurrent();
}
}
