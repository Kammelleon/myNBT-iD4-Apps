// SPDX-License-Identifier: GPL-3.0-only
// the lowest and the highest pressure of a running engine
#ifndef APPS_MODO_SOVIETICO_OIL_EXTREMES_HPP
#define APPS_MODO_SOVIETICO_OIL_EXTREMES_HPP
#include "apps/modo-sovietico/oil/view.hpp"
#include <stdint.h>

namespace oil {
// The pressure falls before anyone reports that the engine stands. So a low value counts once the engine has run on for
// longer than iDrive's last engine speed is taken for a fresh one. A start needs its time as well.
class Extremes {
public:
    enum { build_up_ms = 5000, proof_ms = 2500 };

    Extremes() : lowest_(), highest_(), older_(), newer_(), started_(0), turned_(0) {}

    Value lowest() const { return lowest_; }
    Value highest() const { return highest_; }

    // on every look at the engine; what an engine that stops has shown last is dropped
    void engine(bool running, uint64_t now) {
        if (!running) {
            older_ = newer_ = Value();
            started_ = 0;
            return;
        }
        if (!started_) started_ = turned_ = now;
        if (now < turned_ + proof_ms) return;
        if (older_.valid && (!lowest_.valid || older_.number < lowest_.number)) lowest_ = older_;
        older_ = newer_;
        newer_ = Value();
        turned_ = now;
    }

    void sample(const Value& v, uint64_t ms) {
        if (!v.valid || !started_) return;
        if (!highest_.valid || v.number > highest_.number) highest_ = v;
        if (ms >= started_ + build_up_ms && (!newer_.valid || v.number < newer_.number)) newer_ = v;
    }

private:
    Value lowest_, highest_, older_, newer_;
    uint64_t started_, turned_;
};
}
#endif
