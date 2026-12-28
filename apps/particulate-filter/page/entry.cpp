// SPDX-License-Identifier: GPL-3.0-only
// the Particulate filter plugin: the Sport page with the filter's screen and its files
#include "apps/particulate-filter/page/notifying_page.hpp"
#include "apps/particulate-filter/ram_files.h"

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(FILTER_HOME, "libParticulateFilter.so", RAM3_FILTER_WANT,
    RAM3_FILTER_DID, RAM3_FILTER_LOADED, RAM3_FILTER_PAGE_LOG, RAM3_FILTER_READER_LOG, "particulate_filter");

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "ParticulateFilter", "NBT-Project", sport_page::create<sport_page::NotifyingFilterPage>,
        sport_page::destroy};
}
