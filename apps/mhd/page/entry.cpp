// SPDX-License-Identifier: GPL-3.0-only
// the MHD page: its tabs, its words and its files
#include "apps/mhd/home.h"
#include "apps/mhd/ram_files.h"
#include "platform/control-page/control-page.hpp"
#include "platform/sport-page/sport-page.hpp"
#include <stdio.h>

namespace {
const control_page::Button maps[] = {
    {"map-1", "Map 1", "Map 1 accepted. Check it in MHD.", -1, "Map 1 - active", "Map 1 is active."},
    {"map-2", "Map 2", "Map 2 accepted. Check it in MHD.", -1, "Map 2 - active", "Map 2 is active."},
    {"map-3", "Map 3", "Map 3 accepted. Check it in MHD.", -1, "Map 3 - active", "Map 3 is active."},
    {"map-4", "Map 4", "Map 4 accepted. Check it in MHD.", -1, "Map 4 - active", "Map 4 is active."},
};
const control_page::Button cooling[] = {
    {"cooling-normal", "Normal", "Normal cooling.", -1, 0, 0},
    {"cooling-maximum", "Maximum", "Maximum cooling.", -1, 0, 0},
};
// their picture is the icon of the tab
const control_page::Button flap[] = {
    {"flap-automatic", "Automatic", "The car controls the flap.", 0, 0, 0},
    {"flap-open", "Open", "Flap open.", 1, 0, 0},
    {"flap-closed", "Closed", "Flap closed.", 2, 0, 0},
};
// in the order of the icons in panel/layout.py
const control_page::Tab tabs[] = {{"Map", maps, 4}, {"Cooling", cooling, 2}, {"Exhaust flap", flap, 3}};
}

const control_page::Look control_page::look = {
    tabs, sizeof tabs / sizeof tabs[0], 55000, MHD_HOME "/nbt_mhd",
    "For engines flashed with MHD.", "Only for N55 and S55 engines.", "This MHD tune cannot do that.",
    "Reading the active map...", "No MultiMap is flashed.", "The map did not change."
};

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(MHD_HOME, "libMhdControl.so", RAM3_MHD_WANT,
    RAM3_MHD_DID, RAM3_MHD_LOADED, RAM3_MHD_PAGE_LOG, RAM3_MHD_READER_LOG, "mhd");

void control_page::report(const char* event, const char* detail) {
    char line[120];
    snprintf(line, sizeof line, "%s: %s", event, *detail ? detail : "nothing to say");
    sport_page::note(line);
}

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "MhdControl", "NBT-Project", sport_page::create<control_page::ControlPage>, sport_page::destroy};
}
