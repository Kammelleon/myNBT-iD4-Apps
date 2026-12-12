// SPDX-License-Identifier: GPL-3.0-only
// guards the app's start and the first time its panel is drawn
#ifndef APPS_BOOST_SPORT_PAGE_SESSION_HPP
#define APPS_BOOST_SPORT_PAGE_SESSION_HPP
#include "apps/boost-sport/exchange/exchange.h"
#include "platform/idrive/page_runtime.hpp"

#ifndef SPORT_PROOF_MS
#define SPORT_PROOF_MS 120000
#define SPORT_DRAW_PROOF_MS 20000
#endif

namespace sport_page {
const page_guard::Paths guard = {
    SPORT_HOME, SPORT_HOME "/armed", SPORT_HOME "/attempt", SPORT_HOME "/attempt.tmp",
    SPORT_HOME "/disabled", SPORT_HOME "/disabled.tmp", RAM3_SPORT_LOADED,
    "/fs/usb0/disable_aacp.txt", "/fs/usb1/disable_aacp.txt"
};
const char started[] = SPORT_HOME "/proven", drawing[] = SPORT_HOME "/active", drawn[] = SPORT_HOME "/displayed";

inline void note(const char* message) {
    page_runtime::log(RAM3_SPORT_PAGE_LOG, message);
    printf("BOOST_SPORT %s\n", message);
    fflush(stdout);
}
// only a marker that can be read counts
inline bool present(const char* path) {
    return access(path, F_OK) == 0;
}
// An installation proves its start once. Later starts leave no attempt that a short drive could strand.
inline bool allow() {
    const char* reason = 0;
    const bool ok = present(started) ? page_guard::allow_proven(guard, reason) : page_guard::allow(guard, reason);
    note(reason);
    if (!ok || present(drawn) || !present(drawing)) return ok;
    // the head unit went down while the panel was drawn for the first time
    if (!page_guard::mark(guard.directory, guard.disabled, guard.disabled_tmp)) note("disable write failed");
    note("skip: first display interrupted; disabled");
    return false;
}
// Either proof is written before its attempt goes, so a power cut between the two leaves the proof.
inline bool proveStart() {
    page_guard::mark(guard.directory, started, SPORT_HOME "/proven.tmp");
    return page_guard::prove(guard) || page_guard::absent(guard.attempt);
}
inline bool beginDrawing() {
    return page_guard::mark(guard.directory, drawing, SPORT_HOME "/active.tmp");
}
inline bool endDrawing(bool proven) {
    const bool kept = proven && page_guard::mark(guard.directory, drawn, SPORT_HOME "/displayed.tmp");
    unlink(drawing);
    page_guard::sync_directory(guard.directory);
    return kept;
}
inline void clearRequests() {
    unlink(RAM3_SPORT_WANT);
    unlink(RAM3_SPORT_INPUT);
}
}
#endif
