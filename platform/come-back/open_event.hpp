// SPDX-License-Identifier: GPL-3.0-only
// the action event of every page's description (tools/build/first_start_notice.py) and iDrive's report that it ran
#ifndef PLATFORM_COME_BACK_OPEN_EVENT_HPP
#define PLATFORM_COME_BACK_OPEN_EVENT_HPP
#include "platform/idrive/idrive_framework.hpp"

namespace come_back {

enum { open_event = 7700, open_report = 7702 };

// the log tells whether iDrive took the request
inline bool opened(void* log, const bmw::Parcel&) {
    reinterpret_cast<void (*)(const char*)>(log)("iDrive opened the page");
    return true;
}

inline void listen_opened(bmw::PluginApp& page, void (*log)(const char*)) {
    const bmw::FocusHandler report = {reinterpret_cast<void*>(log), opened};
    page.addHandler(open_report, report);
}

}
#endif
