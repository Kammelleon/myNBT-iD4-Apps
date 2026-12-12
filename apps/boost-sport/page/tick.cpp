// SPDX-License-Identifier: GPL-3.0-only
// arm diagnostics only after the HMI has accepted the first panel
#include "apps/boost-sport/page/page.hpp"
#include "apps/boost-sport/page/launch.hpp"
#include "apps/boost-sport/page/measurements.hpp"
#include "apps/boost-sport/page/image.hpp"

namespace sport_page {
void Page::requestReader(uint64_t now, unsigned mask) {
    if (readerTried_ && !alive(reader_)) {
        if (reader_ > 1) note("diagnostic reader stopped, CDS only until next entry");
        reader_ = 0;
        mask = 0;
    }
    if (!mask) {
        if (requested_) unlink(RAM3_SPORT_WANT);
        requested_ = 0;
        return;
    }
    char line[40];
    const int size = snprintf(line, sizeof line, "%llu 250 %u\n", (unsigned long long)now, mask);
    if (size <= 0 || size >= int(sizeof line) || !publish(RAM3_SPORT_WANT, RAM3_SPORT_WANT ".tmp", line, size)) {
        requested_ = 0;
        unlink(RAM3_SPORT_WANT);
        return;
    }
    requested_ = mask;
    if (!readerTried_) {
        readerTried_ = true;
        if (!alive(reader_)) reader_ = launch(false);
        if (reader_ < 1) note("diagnostic reader unavailable");
    }
}

bool Page::update(uint64_t now) {
    Sample did[5] = {};
    if (requested_ && alive(reader_)) readRecord(did, now, entered_);
    const Request input = {now, unsigned(getpid()), generation_, liveValues(samples_, did, now)};
    if (!publish(RAM3_SPORT_INPUT, RAM3_SPORT_INPUT ".tmp", &input, sizeof input)) return false;
    if (!panel_) panel_ = launch(true);
    if (!alive(panel_)) return false;
    Response header;
    const int result = receiveImage(header, png_, generation_, sequence_, now);
    if (result < 0 || !recent(now, lastFrame_, sequence_ ? 2200 : 5000)) return false;
    if (result) lastFrame_ = header.stamp;
    if (result == 2) {
        const bool first = !sequence_;
        const unsigned epoch = generation_;
        pthread_mutex_unlock(&lock_);
        const bool sent = show(this, png_, header.bytes);
        pthread_mutex_lock(&lock_);
        if (!shown_ || !started_ || failed_ || closing_ || generation_ != epoch) return true;
        now = page_runtime::now_ms();
        if (!sent || !now || veto()) return false;
        sequence_ = header.sequence;
        if (first) note("image accepted");
    }
    const bool ready = sequence_ && recent(now, lastFrame_, 1400) && alive(panel_);
    requestReader(now, ready ? demandMask(samples_, now, firstQuery_) : 0);
    return true;
}

void Page::tick() {
    pthread_mutex_lock(&lock_);
    const uint64_t now = page_runtime::now_ms();
    if (shown_ && !closing_ && !started_) {
        if (!beginSession()) fail("session guard failed");
        else {
            started_ = true;
            ++generation_;
            entered_ = lastFrame_ = now;
            memset(samples_, 0, sizeof samples_);
            clearRequests();
            firstQuery_ = lastQuery_ = 0;
            seen_ = requested_ = sequence_ = 0;
            readerTried_ = false;
            if (!alive(panel_)) panel_ = 0;
            unlink(RAM3_SPORT_FRAME);
        }
    }
    if (shown_ && !closing_ && (veto() || !now || !update(now))) fail("panel or heartbeat failed");
    pending_ = shown_ && !failed_ && !closing_;
    const bool again = pending_;
    const bool clear = (!again || !started_) && !closing_ && sequence_;
    const bool query = again && started_ && !recent(now, created_, 3000) && !recent(now, lastQuery_, 1500);
    if (query) {
        if (!firstQuery_) firstQuery_ = now;
        lastQuery_ = now;
    }
    pthread_mutex_unlock(&lock_);
    if (clear) clearImage(this);
    if (!again) unsubscribe();
    if (query) {
        subscribe();
        requestCurrent();
    }
    if (again) post(&tick_, 150);
}
}
