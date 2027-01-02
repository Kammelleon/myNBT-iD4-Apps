// SPDX-License-Identifier: GPL-3.0-only
// the press of the button, the question, the one run of nbt_dpfreq and what came of it
#ifndef APPS_PARTICULATE_FILTER_PAGE_REQUEST_HPP
#define APPS_PARTICULATE_FILTER_PAGE_REQUEST_HPP
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

namespace particulate {
// the page's popups in the order of its description, counted from 1
enum Popup { no_popup, ask_popup, wait_popup, reason_popup };

// a line of a popup beside the split screen holds about 27 characters
inline const char* reasonFor(const char* outcome) {
    static const char* const texts[][2] = {
        {"done", "Regeneration requested."},  {"unconfirmed", "Not confirmed."},
        {"busy", "Diagnosis is busy."},       {"no-link", "No diagnostic link."},
        {"no-start", "No diagnostic link."},  {"no-answer", "No answer from the car."},
        {"unsupported", "Not supported in this car."}, {"recent", "Already asked just now."},
        {"blocked-engine-off", "Start the engine first."}, {"blocked-cold", "Warm up the engine first."},
        {"blocked-locked", "Locked by the engine unit."},  {"blocked-running", "Already regenerating."},
        {"blocked-unknown", "Engine state unknown."},
    };
    if (!strncmp(outcome, "refused-", 8)) return "The engine unit refused it.";
    for (unsigned i = 0; i < sizeof texts / sizeof texts[0]; ++i)
        if (!strcmp(outcome, texts[i][0])) return texts[i][1];
    return "Not sent.";
}

// "<id> <outcome>\n"; false for a record of another run
inline bool readOutcome(const char* path, const char* id, char* outcome, size_t size) {
    char line[96];
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return false;
    const ssize_t used = read(fd, line, sizeof line - 1);
    close(fd);
    const size_t length = strlen(id);
    if (used <= 0 || line[used - 1] != '\n' || memchr(line, 0, used)) return false;
    line[used - 1] = 0;
    if (strncmp(line, id, length) || line[length] != ' ' || strlen(line + length + 1) >= size) return false;
    strcpy(outcome, line + length + 1);
    return true;
}

class Request {
public:
    enum { send_ms = 6000, question_ms = 120000, ready_ms = 500, reason_ms = 15000 };
    Request() : asked_(0), ready_(0), answered_(0), answer_(""), start_(false), busy_(false), cancelled_(false),
                hidden_(false), id_(), until_(), args_() {}

    const char* answer() const { return answer_; }
    Popup popup() const {
        if (start_ || busy_) return hidden_ ? no_popup : wait_popup;
        return asked_ ? ask_popup : *answer_ ? reason_popup : no_popup;
    }
    void reset() { *this = Request(); }
    void tick(uint64_t now) {
        if (asked_ && now - asked_ >= question_ms) asked_ = 0;
        if (*answer_ && now - answered_ > reason_ms) answer_ = "";
    }

    // running: the page already sees a regeneration
    void press(bool running, uint64_t now) {
        if (start_ || busy_) return;
        asked_ = ready_ = 0;
        answer_ = "";
        if (running) return say("blocked-running", now);
        asked_ = now;
    }
    void confirm(uint64_t now) {
        tick(now);
        // until the knob stands on Cancel a press can meet the place it had the last time
        if (!asked_ || !ready_ || now < ready_ + ready_ms) return;
        asked_ = 0;
        start_ = true;
        cancelled_ = hidden_ = false;
        snprintf(id_, sizeof id_, "%llu", static_cast<unsigned long long>(now));
        launches(now);
    }
    void ready(Popup popup, uint64_t now) { if (popup == ask_popup) ready_ = now; }
    void closed(Popup popup) {
        if (popup == reason_popup) { answer_ = ""; return; }
        asked_ = 0;
        // with the menu key the page goes next, so nothing may be sent any more
        hidden_ = start_ || busy_;
        cancel();
    }
    void cancel() { cancelled_ = cancelled_ || start_ || busy_; }
    bool cancelled() const { return cancelled_; }

    const char* const* task(const char* program) {
        if (!start_) return 0;
        start_ = false;
        busy_ = true;
        args_[0] = program;
        args_[1] = until_;
        args_[2] = id_;
        args_[3] = 0;
        return args_;
    }
    // the time to send runs from here, not from the press: the reader can hold the tunnel for seconds
    void launches(uint64_t now) { snprintf(until_, sizeof until_, "%llu", (unsigned long long)(now + send_ms)); }

    // ran: the program started, so without its word it may have sent the request
    const char* ended(const char* path, bool ran, uint64_t now) {
        char outcome[40];
        if (!ran) strcpy(outcome, "no-start");
        else if (!readOutcome(path, id_, outcome, sizeof outcome)) strcpy(outcome, "unconfirmed");
        const bool silent = cancelled_ && !ran;
        busy_ = start_ = cancelled_ = hidden_ = false;
        if (!silent) say(outcome, now);
        return answer_;
    }

private:
    void say(const char* outcome, uint64_t now) {
        answer_ = reasonFor(outcome);
        answered_ = now;
    }

    uint64_t asked_, ready_, answered_;
    const char* answer_;
    bool start_, busy_, cancelled_, hidden_;
    char id_[24], until_[24];
    const char* args_[4];
};
}
#endif
