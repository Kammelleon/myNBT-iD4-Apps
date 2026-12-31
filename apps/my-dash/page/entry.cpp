// SPDX-License-Identifier: GPL-3.0-only
// the My BMW plugin: the Sport page with its screen and files
#include "apps/my-dash/page/screen.hpp"
#include "apps/my-dash/ram_files.h"

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(DASH_HOME, "libMyDash.so", RAM3_DASH_WANT,
    RAM3_DASH_DID, RAM3_DASH_LOADED, RAM3_DASH_PAGE_LOG, RAM3_DASH_READER_LOG, "my-dash");

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "MyDash", "NBT-Project", sport_page::create<sport_page::Dash>, sport_page::destroy};
}
