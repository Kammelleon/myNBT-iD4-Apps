// SPDX-License-Identifier: GPL-3.0-only
// the right side of the M styles, drawn by art/column.py
#ifndef APPS_PARTICULATE_FILTER_FILTER_COLUMN_HPP
#define APPS_PARTICULATE_FILTER_FILTER_COLUMN_HPP
#include "apps/particulate-filter/filter/filter_set.hpp"
#include "platform/sport-page/dial.hpp"

namespace particulate {

// 21 models from first on; a bar of 1000 km with a mark at the average
template<unsigned last, unsigned first> struct ColumnSet : FilterSet<last> {
    enum { bands = 55070, markers = 55120, band_km = 1000, band_sectors = 6 };
    enum { band_blades = band_sectors * sport_page::dial::blades };

    void column(const View& v, unsigned base, bool miles) {
        this->number(first, base, 5, View::shown_km(v.since_km, miles));
        const unsigned lit = v.since_km.valid ? this->level(v.since_km.number, band_km, band_blades) : 0;
        for (unsigned i = 0; i < band_sectors; ++i) this->at(first + 5 + i) = sport_page::dial::image(bands, i, lit);
        const bool marked = v.average_km.valid;
        this->at(first + 11) = markers + (marked ? 1 + this->level(v.average_km.number, band_km, band_blades) : 0);
        this->number(first + 12, base, 4, View::shown_km(v.average_km, miles));
        this->number(first + 16, base, 5, v.count);
    }
};

}
#endif
