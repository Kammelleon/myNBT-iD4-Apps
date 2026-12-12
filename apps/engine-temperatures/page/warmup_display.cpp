// SPDX-License-Identifier: GPL-3.0-only
// update the iDrive text models for warm-up status, trends and time
#include "apps/engine-temperatures/page/page.hpp"
#include <string.h>

namespace temperatures {
void Page::drawText(unsigned index, const char* text) {
    unsigned short wide[label_size] = {};
    for (unsigned i = 0; text[i] && i + 1 < label_size; ++i)
        wide[i] = text[i] == '\x01' ? 0xb0 : static_cast<unsigned char>(text[i]);
    if (memcmp(labels_[index], wide, sizeof wide) &&
        updateModel(70 + index, bmw::BasicString<unsigned short>(wide)))
        memcpy(labels_[index], wide, sizeof wide);
}

void Page::drawRow(unsigned index, const Row& row) {
    static const char* const states[] = {"--", "Cold", "Warming", "Ready"};
    drawText(index, states[row.state]);
    char trend[label_size] = {}, eta[label_size] = {};
    const int rate = row.trend_tenths_per_min;
    if (rate) {
        const int magnitude = rate < 0 ? -rate : rate;
        snprintf(trend, sizeof trend, "%c%d.%d \x01" "C/min",
                 rate < 0 ? '-' : '+', magnitude / 10, magnitude % 10);
    }
    if (row.eta_min == under_minute) strcpy(eta, "under 1 min");
    else if (row.eta_min != no_eta) snprintf(eta, sizeof eta, "ready in about %d min", row.eta_min);
    drawText(index + 1, trend);
    drawText(index + 2, eta);
}

void Page::drawWarmup(const WarmupView& view) {
    drawRow(0, view.coolant);
    drawRow(3, view.oil);
    char timer[label_size] = {};
    if (view.timer != hidden)
        snprintf(timer, sizeof timer, "%s %llu:%02u",
                 view.timer == running ? "Engine running" : "Warm after",
                 static_cast<unsigned long long>(view.elapsed_s / 60), unsigned(view.elapsed_s % 60));
    drawText(6, timer);
}
}
