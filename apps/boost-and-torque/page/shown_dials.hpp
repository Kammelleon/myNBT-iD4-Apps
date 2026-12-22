// SPDX-License-Identifier: GPL-3.0-only
// accepted models and the retry delay for each refused update
#ifndef APPS_BOOST_AND_TORQUE_PAGE_SHOWN_DIALS_HPP
#define APPS_BOOST_AND_TORQUE_PAGE_SHOWN_DIALS_HPP
#include "apps/boost-and-torque/page/dial_values.hpp"

namespace page_values {
class Retries {
    struct Model {
        unsigned failures, skip;
        Display::Value wanted;
        bool due(const Display::Value& value) {
            if (wanted != value) failures = skip = 0;
            wanted = value;
            if (!skip) return true;
            --skip;
            return false;
        }
        void record(bool attempted, bool delivered, unsigned& unconfirmed) {
            if (delivered) failures = 0;
            else if (attempted && ++failures > 8) {
                failures = skip = 8;
                ++unconfirmed;
            }
        }
    };
public:
    Retries() : models_() {}

    Changes due(const Display& wanted, Changes changed) {
        for (unsigned i = 0; i < Display::count; ++i)
            if (!models_[i].due(wanted.value(i))) changed.models[i] = false;
        return changed;
    }

    void record(const Changes& changed, const Changes& delivered, unsigned& unconfirmed) {
        for (unsigned i = 0; i < Display::count; ++i)
            models_[i].record(changed.models[i], delivered.models[i], unconfirmed);
    }
private:
    Model models_[Display::count];
};

class Shown {
public:
    Shown() : values_() {}

    void refresh() {
        for (unsigned i = 0; i < Display::live; ++i) values_[i] = Display::Value();
    }

    Changes compare(const Display& current) const {
        Changes changed;
        for (unsigned i = 0; i < Display::count; ++i) changed.models[i] = values_[i] != current.value(i);
        return changed;
    }

    bool complete(const Display& current) const {
        for (unsigned i = 0; i < Display::count; ++i)
            if (values_[i] != current.value(i)) return false;
        return true;
    }

    void record(const Display& current, const Changes& changed, const Changes& delivered) {
        for (unsigned i = 0; i < Display::count; ++i)
            if (changed.models[i]) values_[i] = delivered.models[i] ? current.value(i) : Display::Value();
    }

private:
    Display::Value values_[Display::count];
};
}
#endif
