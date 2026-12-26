// SPDX-License-Identifier: GPL-3.0-only
// the Injectors plugin: the Sport page with the injectors' screen and its files
#include "apps/injectors/page/injector_page.hpp"
#include "apps/injectors/ram_files.h"

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(INJECTORS_HOME, "libInjectors.so", RAM3_INJECTORS_WANT,
    RAM3_INJECTORS_DID, RAM3_INJECTORS_LOADED, RAM3_INJECTORS_PAGE_LOG, RAM3_INJECTORS_READER_LOG, "injectors");

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "Injectors", "NBT-Project", sport_page::create<sport_page::InjectorPage>, sport_page::destroy};
}
