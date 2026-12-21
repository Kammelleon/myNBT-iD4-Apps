// SPDX-License-Identifier: GPL-3.0-only
// the xDrive plugin: the Sport page with the xDrive screen and its files
#include "apps/xdrive/page/status.hpp"
#include "platform/sport-page/sport-page.hpp"
#include "apps/xdrive/ram_files.h"

#define XDRIVE_HOME "/var/opt/hmi/data/rw/Plugins/XDrive"

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(XDRIVE_HOME, "libXDrive.so", RAM3_XDRIVE_WANT,
    RAM3_XDRIVE_DID, RAM3_XDRIVE_LOADED, RAM3_XDRIVE_PAGE_LOG, RAM3_XDRIVE_READER_LOG, "xdrive");

void sport_page::reportXDrive(const xdrive::Readings& data) {
    using namespace xdrive;
    char line[200];
    snprintf(line, sizeof line, "xDrive fresh=%02X refused=%02X ids=%06X/%06X/%06X DBE1=%02X at_ms=%llu "
             "4002=%08X at_ms=%llu", data.present, data.refused, data.value[Dsc], data.value[Lmv], data.value[Egs],
             data.value[Function], (unsigned long long)data.stamp[Function],
             data.value[Target], (unsigned long long)data.stamp[Target]);
    note(line);
}

const char* const sport_page::switch_program = XDRIVE_HOME "/nbt_xdrive";

void sport_page::reportSwitch(const char* event, const char* detail) {
    char line[120];
    snprintf(line, sizeof line, "xDrive switch %s: %s", event, *detail ? detail : "nothing to say");
    note(line);
}

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "XDrive", "NBT-Project", sport_page::create<sport_page::XDrive>, sport_page::destroy};
}
