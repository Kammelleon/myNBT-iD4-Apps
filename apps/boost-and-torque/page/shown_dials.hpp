// SPDX-License-Identifier: GPL-3.0-only
// accepted image models and the retry delay for each refused update
#ifndef APPS_BOOST_AND_TORQUE_PAGE_SHOWN_DIALS_HPP
#define APPS_BOOST_AND_TORQUE_PAGE_SHOWN_DIALS_HPP
#include "apps/boost-and-torque/page/dial_values.hpp"

namespace page_values {
class Retries {
    struct Model {
        unsigned failures, skip, wanted;
        bool due(unsigned image) {
            if (wanted != image) failures = skip = 0;
            wanted = image;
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
    Retries() : images_() {}

    Changes due(const Display& wanted, Changes changed) {
        for (unsigned i = 0; i < Display::count; ++i)
            if (!images_[i].due(wanted.ids[i])) changed.images[i] = false;
        return changed;
    }

    void record(const Changes& changed, const Changes& delivered, unsigned& unconfirmed) {
        for (unsigned i = 0; i < Display::count; ++i)
            images_[i].record(changed.images[i], delivered.images[i], unconfirmed);
    }
private:
    Model images_[Display::count];
};

class Shown {
public:
    Shown() : ids_() {}

    Changes compare(const Display& current) const {
        Changes changed;
        for (unsigned i = 0; i < Display::count; ++i) changed.images[i] = ids_[i] != current.ids[i];
        return changed;
    }

    bool complete(const Display& current) const {
        for (unsigned i = 0; i < Display::count; ++i)
            if (ids_[i] != current.ids[i]) return false;
        return true;
    }

    void record(const Display& current, const Changes& changed, const Changes& delivered) {
        for (unsigned i = 0; i < Display::count; ++i)
            if (changed.images[i]) ids_[i] = delivered.images[i] ? current.ids[i] : 0;
    }

private:
    unsigned ids_[Display::count];
};
}
#endif
