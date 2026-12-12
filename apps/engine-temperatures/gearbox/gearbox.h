// SPDX-License-Identifier: GPL-3.0-only
// gearbox probe and polling policy
#ifndef NBT_GEARBOX_H
#define NBT_GEARBOX_H

#include "platform/most-dsi/tunnel/lock/lock.h"
#include "platform/most-dsi/tunnel/transport/transport.h"

namespace gearbox {
namespace tunnel = nbt::tunnel;

enum { kConnectMs = 8000, kSummaryMs = 60000 };
enum State { Waiting, Value, Stale, Invalid, Unavailable };

struct Options {
    const char* output;
    const char* control;
    int period_ms, idle_s;
    bool verbose;
    Options() : output(NULL), control(NULL), period_ms(5000), idle_s(30), verbose(false) {}
};

struct Record {
    State state;
    int celsius, raw;
    long long age_ms;
    char reason[16];
};

struct Stats {
    unsigned asked, positive, pending, negative, timeout, count;
    int answer_ms[32];
    Stats() : asked(0), positive(0), pending(0), negative(0), timeout(0), count(0), answer_ms() {}
    void answer(const tunnel::Reply& reply);
    int medianMs() const;
    int maxMs() const;
};

struct Ports {
    virtual tunnel::ReaderLock::Result lock(long long now_ms, long long deadline_ms) = 0;
    virtual bool held() = 0;
    virtual bool start() = 0;
    virtual tunnel::Connection connection() = 0;
    virtual bool ask(tunnel::Read read, long long now_ms) = 0;
    virtual tunnel::Reply poll(long long now_ms) = 0;
    virtual void halt() = 0;
    virtual bool publish(const Record& record) = 0;
    virtual void summary(const Stats& stats) = 0;
protected:
    ~Ports() {}
};

int celsius(unsigned raw);
bool parse(int argc, char** argv, Options& options);
const char* stateName(State state);
bool writeRecord(const char* path, const Record& record, long pid);

}
#endif
