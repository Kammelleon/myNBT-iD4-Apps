// SPDX-License-Identifier: GPL-3.0-only
// the Modo Sovietico plugin: the Sport page with its screen and its files
#include "apps/modo-sovietico/page/screen.hpp"
#include "apps/modo-sovietico/ram_files.h"

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(MODO_SOVIETICO_HOME, "libModoSovietico.so",
    RAM3_MODO_SOVIETICO_WANT, RAM3_MODO_SOVIETICO_DID, RAM3_MODO_SOVIETICO_LOADED, RAM3_MODO_SOVIETICO_PAGE_LOG,
    RAM3_MODO_SOVIETICO_READER_LOG, "modo-sovietico");

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "ModoSovietico", "NBT-Project", sport_page::create<sport_page::Telemetry>, sport_page::destroy};
}
