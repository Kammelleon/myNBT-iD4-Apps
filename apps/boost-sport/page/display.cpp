// SPDX-License-Identifier: GPL-3.0-only
// submit guarded images and reserve the last image number for a clear
#include "apps/boost-sport/page/page.hpp"
#include "platform/idrive/clear_png.hpp"
#include "apps/boost-sport/page/image.hpp"
#include "platform/idrive/image_budget.hpp"

namespace sport_page {
namespace {
using idrive_picture::final_clear;
unsigned image_calls;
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
    ++generation_;
    entered_ = lastFrame_ = now;
    memset(samples_, 0, sizeof samples_);
    for (int i = 0; i < 4; ++i) polls_[i].refresh();
    clearRequests();
    firstQuery_ = firstShown_ = readerAsked_ = 0;
    seen_ = permission_.mask = sequence_ = panelStarts_ = readerStarts_ = refused_ = frameBytes_ = 0;
    unlink(RAM3_SPORT_FRAME);
    if (hasImage_ && !blank() && shown_ && started_ && image_calls < final_clear)
        fail("image clear failed");
}

// focus can change while the dispatcher waits for the image call to return
bool Page::presentImage(const unsigned char* png, unsigned bytes) {
    imagePending_ = true;
    pthread_mutex_unlock(&lock_);
    const bool ok = show(this, png, bytes, image_calls);
    pthread_mutex_lock(&lock_);
    imagePending_ = false;
    if (!started_) finishDrawing();
    return ok;
}

bool Page::blank() {
    ++blankTries_;
    const bool ok = presentImage(clear_png, sizeof clear_png);
    hasImage_ = !ok;
    return ok;
}

bool Page::frame(const Response& header, uint64_t& now) {
    const bool first = !frameBytes_;
    if (first || frameBytes_ != header.bytes || frameChecksum_ != header.checksum) {
        hasImage_ = true;
        blankTries_ = 0;
        const bool sent = presentImage(png_, header.bytes);
        if (!started_ || !shown_) return true;
        now = page_runtime::now_ms();
        if (!sent || !now) return false;
        frameBytes_ = header.bytes;
        frameChecksum_ = header.checksum;
    }
    sequence_ = header.sequence;
    if (!firstShown_) firstShown_ = now;
    if (first) note("image update accepted");
    return true;
}

bool Page::stopForBudget() {
    if (!focused_ || visitPending_ || image_calls < final_clear) return false;
    if (budgetNoted_) return true;
    budgetNoted_ = true;
    shown_ = false;
    clearRequests();
    note("image budget of this iDrive session used up");
    if (image_calls == final_clear) blank();
    finishDrawing();
    return true;
}
}
