// SPDX-License-Identifier: GPL-3.0-only
// the Trip Cost plugin: the Sport page with the Trip Cost screen and its files
#include "apps/trip-cost/page/screen.hpp"
#include "apps/trip-cost/ram_files.h"

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(COST_HOME, "libTripCost.so", RAM3_COST_WANT,
    RAM3_COST_DID, RAM3_COST_LOADED, RAM3_COST_PAGE_LOG, RAM3_COST_READER_LOG, "trip-cost");

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "TripCost", "NBT-Project", sport_page::create<sport_page::TripCost>, sport_page::destroy};
}
