// SPDX-License-Identifier: GPL-3.0-only
// guard the initial app start and each visible page session separately
#ifndef APPS_BOOST_SPORT_PAGE_SESSION_HPP
#define APPS_BOOST_SPORT_PAGE_SESSION_HPP
#include "apps/boost-sport/exchange/exchange.h"
#include "platform/idrive/page_runtime.hpp"

#ifndef SPORT_PROOF_MS
#define SPORT_PROOF_MS 120000
#endif

namespace sport_page {
const page_guard::Paths guard = {
    SPORT_HOME, SPORT_HOME "/armed", SPORT_HOME "/attempt", SPORT_HOME "/attempt.tmp",
    SPORT_HOME "/disabled", SPORT_HOME "/disabled.tmp", RAM3_SPORT_LOADED,
    "/fs/usb0/disable_aacp.txt", "/fs/usb1/disable_aacp.txt"
};
inline void note(const char* message) {
    page_runtime::log(RAM3_SPORT_PAGE_LOG, message);
    printf("BOOST_SPORT %s\n", message);
    fflush(stdout);
}
inline bool veto() {
    return !page_guard::absent(guard.usb0) || !page_guard::absent(guard.usb1)
        || !page_guard::absent(guard.disabled) || access(guard.armed, F_OK) != 0;
}
inline void disable(const char* why) {
    if (!page_guard::mark(guard.directory, guard.disabled, guard.disabled_tmp)) note("disable write failed");
    note(why);
}
inline bool allow() {
    const char* reason = 0;
    const bool ok = page_guard::allow(guard, reason);
    note(reason);
    if (!ok) return false;
    if (page_guard::absent(SPORT_HOME "/active")) return true;
    disable("interrupted session");
    return false;
}
inline bool beginSession() {
    return !veto() && page_guard::mark(guard.directory, SPORT_HOME "/active", SPORT_HOME "/active.tmp");
}
inline void clearRequests() {
    unlink(RAM3_SPORT_WANT);
    unlink(RAM3_SPORT_INPUT);
}
inline void endSession() {
    clearRequests();
    if (unlink(SPORT_HOME "/active") != 0) disable("session close failed");
    page_guard::sync_directory(guard.directory);
}
}
#endif
