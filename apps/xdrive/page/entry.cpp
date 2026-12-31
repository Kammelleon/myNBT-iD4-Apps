// SPDX-License-Identifier: GPL-3.0-only
// the xDrive plugin: the Sport page with the xDrive screen and its files
#include "apps/xdrive/page/status.hpp"
#include "platform/sport-page/sport-page.hpp"
#include "apps/xdrive/home.h"
#include "apps/xdrive/ram_files.h"


const sport_page::Files sport_page::files = SPORT_PAGE_FILES(XDRIVE_HOME, "libXDrive.so", RAM3_XDRIVE_WANT,
    RAM3_XDRIVE_DID, RAM3_XDRIVE_LOADED, RAM3_XDRIVE_PAGE_LOG, RAM3_XDRIVE_READER_LOG, "xdrive");

void sport_page::reportXDrive(const xdrive::Readings& data, const char* gearbox) {
    using namespace xdrive;
    static const char* const brakes[] = {"unknown", "released", "set"};
    char line[200], function[8] = "none", request[12] = "none";
    // a zero that was never read would look like xDrive switched off
    if (data.has(Function)) snprintf(function, sizeof function, "%02X", data.value[Function]);
    if (data.has(Target)) snprintf(request, sizeof request, "%08X", data.value[Target]);
    snprintf(line, sizeof line, "xDrive fresh=%02X refused=%02X ids=%06X/%06X/%06X DBE1=%s at_ms=%llu "
             "4002=%s at_ms=%llu gearbox=%s brake=%s", data.present, data.refused, data.value[Dsc],
             data.value[Lmv], data.value[Egs], function, (unsigned long long)data.stamp[Function], request,
             (unsigned long long)data.stamp[Target], gearbox, brakes[data.brake]);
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
