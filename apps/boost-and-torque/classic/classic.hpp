// SPDX-License-Identifier: GPL-3.0-only
// Classic gauges and iDrive text for the boost and torque reader
#ifndef APPS_BOOST_AND_TORQUE_CLASSIC_CLASSIC_HPP
#define APPS_BOOST_AND_TORQUE_CLASSIC_CLASSIC_HPP
#include "apps/boost-and-torque/readings.hpp"
#include "platform/sport-page/classic.hpp"

namespace page_values {
typedef sport_page::ClassicSet<31, 66, 16> Gauges;

struct Display : Gauges {
    enum { images = Gauges::count, count = images + words, live = count, steps = sport_page::dial::count };
    enum Word { boost_scale, torque_scale = 5, pressure = 10, moment, boost_unit, torque_unit,
                boost_name, torque_name };
    Dial dials[dial_count];

    struct Value {
        unsigned image;
        char text[sport_page::word_size];
        bool operator!=(const Value& other) const {
            return image != other.image || strcmp(text, other.text) != 0;
        }
    };

    static unsigned model(unsigned i) { return start + i; }

    Value value(unsigned i) const {
        Value result = Value();
        if (i < images) result.image = ids[i];
        else memcpy(result.text, texts[i - images], sizeof result.text);
        return result;
    }

    bool send(bmw::PluginApp& page, unsigned i) const {
        if (i < images) return page.updateModel(model(i), bmw::ImageID(ids[i]));
        return page.updateModel(model(i), texts[i - images]);
    }

    void pair(unsigned first, unsigned base, unsigned boost_steps, unsigned torque_steps) {
        at(first) = at(first + 1) = base;
        gauge(first + 2, base + 1, boost_steps, dials[boost].valid);
        gauge(first + 2 + sport_page::dial::sectors, base + 1, torque_steps, dials[torque].valid);
    }

    void render(const units::Choice& shown) {
        const Dial& p = dials[boost];
        const Dial& t = dials[torque];
        const int end_psi = 32, end_lb_ft = 600;
        const unsigned boost_steps = shown.psi ? level(p.value, end_psi * 10, steps) : p.lit;
        const unsigned torque_steps = shown.pound_feet ? level(t.value, end_lb_ft, steps) : t.lit;
        pair(31, 55000, boost_steps, torque_steps);
        pair(49, 55100, boost_steps, torque_steps);
        const char* const bar[] = {"0", "0.5", "1", "1.5", "2"};
        for (int i = 0; i < 5; ++i) {
            if (shown.psi) whole(boost_scale + i, end_psi * i / 4, true);
            else word(boost_scale + i, bar[i]);
            whole(torque_scale + i, (shown.pound_feet ? end_lb_ft : 800) * i / 4, true);
        }
        fraction(pressure, p.value, p.valid, shown.psi ? 1 : 2);
        whole(moment, t.value, t.valid);
        word(boost_unit, shown.psi ? "psi" : "bar");
        word(torque_unit, shown.pound_feet ? "lb-ft" : "Nm");
        word(boost_name, "Boost");
        word(torque_name, "Torque");
    }
};
}
#endif
