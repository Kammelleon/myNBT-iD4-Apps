// SPDX-License-Identifier: GPL-3.0-only
// the channels of one reading: one asked directly, or up to two through the control unit's temporary list
#ifndef PLATFORM_SPORT_READER_GROUP_HPP
#define PLATFORM_SPORT_READER_GROUP_HPP

#include "platform/diagnostic-list/diagnostic-list.hpp"
#include "platform/sport-reader/demand.hpp"

namespace sport {

class Group {
public:
    enum { most = diagnostic_list::max_sources };

    Group() : listed_(false), count_(0), index_(), values_() {}

    // Starts with the first channel. A listed one takes the next listed channel of the same control unit along,
    // so that a value and its target come from one reply, unless either is to be read alone.
    Group(unsigned first, unsigned mask, unsigned alone)
        : listed_((listedChannels() & bit(first)) != 0), count_(0), index_(), values_() {
        add(first);
        const unsigned partners = mask & listedChannels() & ~alone;
        for (unsigned i = first + 1; listed_ && !(alone & bit(first)) && i < channelCount && count_ < most; ++i)
            if ((partners & bit(i)) && channel(i).ecu == channel(first).ecu) add(i);
    }

    bool listed() const { return listed_; }
    // a value inside a longer reply
    bool block() const { return !listed_ && count_ && blockPlace(index_[0]); }
    unsigned count() const { return count_; }
    unsigned index(unsigned i) const { return index_[i]; }
    unsigned last() const { return index_[count_ - 1]; }
    unsigned raw(unsigned i) const { return values_[i]; }
    unsigned step() const { return listed_ ? unsigned(list_.step) + 1 : 0; }  // 0 when asked directly
    bool settles(unsigned nrc) const { return !listed_ || diagnostic_list::lasting(nrc); }
    bool finished() const { return !listed_ || list_.step == diagnostic_list::read_list; }
    void advance() { list_.step = diagnostic_list::Step(list_.step + 1); }

    unsigned mask() const {
        unsigned bits = 0;
        for (unsigned i = 0; i < count_; ++i) bits |= bit(index_[i]);
        return bits;
    }

    std::vector<uint8_t> request() const {
        if (!count_) return std::vector<uint8_t>();
        if (!listed_) return sport::request(index_[0]);
        return diagnostic_list::tunnelled(channel(index_[0]).ecu, list_.request());
    }

    // kValue also when a step before the last one is done
    Result decode(const uint8_t* p, size_t size, Reading& out) {
        if (!listed_) {
            const Result result = sport::decode(index_[0], p, size, out);
            values_[0] = out.raw;
            return result;
        }
        const uint8_t* uds = NULL;
        unsigned length = 0;
        const Result reply = unwrap(channel(index_[0]).ecu, p, size, uds, length, out);
        if (reply != kValue) return reply;
        switch (list_.answer(uds, length, values_, out.nrc)) {
            case diagnostic_list::pending: return kPending;
            case diagnostic_list::refused: return kRefused;
            case diagnostic_list::foreign: return kBad;
            default: break;
        }
        out.raw = values_[0];
        out.bytes = channel(index_[0]).bytes;
        return kValue;
    }

private:
    void add(unsigned i) {
        index_[count_++] = i;
        list_.add(channel(i).did, channel(i).bytes);
    }

    bool listed_;
    unsigned count_, index_[most], values_[most];
    diagnostic_list::List list_;
};

// whose turn it is, and which channels a control unit has refused
class Rotation {
public:
    Rotation() : next_(0), refused_(0), alone_(0), losses_(0), blocks_(0), answered_(false) {}

    unsigned next() const { return next_; }
    unsigned refused() const { return refused_; }

    // the next channels of the mask, which must not be empty
    Group take(unsigned mask) {
        while (!(mask & bit(next_))) next_ = (next_ + 1) % channelCount;
        return Group(next_, mask, alone_);
    }

    // A refused pair is asked again one by one. Three lost lists in a row end the lists while a direct read answers in
    // between; with lists alone, or when the direct read is lost too, the car may be asleep.
    void done(const Group& group, bool refused, bool lost) {
        if (group.listed()) losses_ = lost ? losses_ + 1 : 0;
        else if (lost && !group.block()) losses_ = 0;
        // a block that gets no usable answer three times, while the lists do, stays off
        if (!group.block()) answered_ = answered_ || !lost;
        else if (lost && answered_ && ++blocks_ == most_losses) refused_ |= group.mask();
        if (group.block()) answered_ = false;
        if (losses_ == most_losses && direct()) refused_ |= listedChannels();
        if (refused && group.count() > 1) {
            alone_ |= group.mask();
            return;
        }
        if (refused) refused_ |= group.mask();
        // a channel between the two of a list has its turn next
        const unsigned after = group.index(0) + 1;
        next_ = (group.last() > after ? after : group.last() + 1) % channelCount;
    }

private:
    static bool direct() {
        for (unsigned i = 0; i < channelCount; ++i)
            if (channel(i).did && !(listedChannels() & bit(i)) && !blockPlace(i)) return true;
        return false;
    }

    enum { most_losses = 3 };
    unsigned next_, refused_, alone_, losses_, blocks_;
    bool answered_;
};

}

#endif
