// SPDX-License-Identifier: GPL-3.0-only
// publish visible page state and present validated painter frames
#include "apps/engine-temperatures/page/page.hpp"
#include "apps/engine-temperatures/exchange/exchange.hpp"
#include "platform/idrive/clear_png.hpp"
#include "platform/idrive/image.hpp"
#include "platform/idrive/image_budget.hpp"
#ifndef TEMPERATURES_HOST_TEST
#include "platform/idrive/painter_launch.hpp"
#endif
#include <signal.h>

namespace temperatures {
namespace {
const unsigned refresh_ms = 150, startup_ms = 5000, heartbeat_ms = 2200;
const unsigned max_launches = 2;
unsigned image_calls;
}

#ifndef TEMPERATURES_HOST_TEST
static pid_t launchPainter(unsigned visit) {
    char path[] = TEMPERATURES_HOME "/temperature_panel";
    char parent[24], generation[24];
    snprintf(parent, sizeof parent, "%u", unsigned(getpid()));
    snprintf(generation, sizeof generation, "%u", visit);
    char* args[] = {path, parent, generation, 0};
    return idrive_picture::launch(path, args, RAM3_TEMPERATURES_PAINTER_LOG, log);
}

static bool painterAlive(pid_t pid) {
    return idrive_picture::alive(pid);
}

static void stopPainter(pid_t pid) {
    if (pid > 1) kill(pid, SIGTERM);
}
#endif

void Page::leave() {
    stopPainter(painter_);
    painter_ = 0;
    unlink(RAM3_TEMPERATURES_INPUT);
    unlink(RAM3_TEMPERATURES_FRAME);
}

bool Page::present(const unsigned char* png, unsigned bytes) {
    pthread_mutex_unlock(&lock_);
    const bool ok = sport_page::show(this, png, bytes, image_calls);
    pthread_mutex_lock(&lock_);
    return ok;
}

bool Page::clear() {
    using sport_page::clear_png;
    if (image_calls >= idrive_picture::image_budget) return true;
    if (present(clear_png, sizeof clear_png)) return true;
    log("image clear failed");
    return false;
}

bool Page::writeInput(uint64_t now) {
    const Readings values = warmup_.sample().at(now);
    const WarmupView warm = warmup_.view(now);
    const Input input = {now, unsigned(getpid()), visit_,
                         {{{values.coolant, warm.coolant}, {values.oil, warm.oil},
                           {missing, {unavailable, 0, no_eta}}}, warm.timer, warm.elapsed_s}};
    char text[request_bytes];
    const int size = formatInput(text, sizeof text, input);
    return size && publish(RAM3_TEMPERATURES_INPUT, RAM3_TEMPERATURES_INPUT ".tmp", text, size);
}

bool Page::restart(uint64_t now) {
    if (launches_ >= max_launches) return false;
    stopPainter(painter_);
    unlink(RAM3_TEMPERATURES_FRAME);
    ++launches_;
    sequence_ = 0;
    heartbeat_ = now;
    painter_ = launchPainter(visit_);
    if (painter_ <= 1) log("painter unavailable");
    return true;
}

bool Page::receiveFrame(uint64_t now) {
    const int fd = open_record(RAM3_TEMPERATURES_FRAME);
    if (fd < 0) return true;
    Response frame;
    const bool fresh = read(fd, &frame, sizeof frame) == sizeof frame && frame.owner == unsigned(getpid())
        && frame.generation == visit_ && frame.sequence && recent(now, frame.stamp, 1400);
    const bool next = fresh && frame.sequence != sequence_;
    const bool valid = !next || (frame.bytes <= sizeof png_ && read(fd, png_, frame.bytes) == ssize_t(frame.bytes) &&
        sport_page::validPng(png_, frame.bytes) && digest(png_, frame.bytes) == frame.checksum);
    ::close(fd);
    if (!valid) return false;
    if (!fresh) return true;
    heartbeat_ = frame.stamp;
    sequence_ = frame.sequence;
    if (!next || !idrive_picture::changed(frame.bytes, frame.checksum, frame_bytes_, frame_checksum_)) return true;
    const bool first = !frame_bytes_;
    frame_bytes_ = frame.bytes;
    frame_checksum_ = frame.checksum;
    const bool shown = present(png_, frame.bytes);
    if (shown && first) log("image update accepted");
    return shown;
}

bool Page::update(uint64_t now) {
    if (!now || !writeInput(now)) return false;
    if (!painterAlive(painter_) || !recent(now, heartbeat_, sequence_ ? heartbeat_ms : startup_ms))
        return restart(now);
    return receiveFrame(now);
}

void Page::refresh() {
    pthread_mutex_lock(&lock_);
    const unsigned visit = visit_;
    const uint64_t now = page_runtime::now_ms();
    bool cleared = true;
    const bool entry = visible_ && !closing_ && entering_;
    if (entry) {
        entering_ = false;
        launches_ = sequence_ = frame_bytes_ = frame_checksum_ = 0;
        cleared = clear();
    }
    if (visible_ && !closing_ && visit == visit_ && !failed_) {
        const bool budget = image_calls >= idrive_picture::final_clear;
        const bool ok = !budget && cleared && update(now);
        if (visit == visit_ && visible_ && !closing_ && (!ok || image_calls >= idrive_picture::final_clear)) {
            failed_ = true;
            leave();
            log(ok || budget ? "image budget of this iDrive session used up" : "panel or heartbeat failed");
            if (!entry || !cleared) clear();
        }
    }
    pending_ = visible_ && !closing_ && !failed_;
    const bool pending = pending_;
    const unsigned delay_ms = entering_ ? 0 : refresh_ms;
    pthread_mutex_unlock(&lock_);
    if (pending) post(&tick_, delay_ms);
}
}
