// SPDX-License-Identifier: GPL-3.0-only
// page runtime paths and logging
#ifndef APPS_BOOST_AND_TORQUE_PAGE_PAGE_RUNTIME_HPP
#define APPS_BOOST_AND_TORQUE_PAGE_PAGE_RUNTIME_HPP

#include "apps/boost-and-torque/ram_files.h"
#include "platform/idrive/page_runtime.hpp"

namespace page_runtime {
#define BOOST_AND_TORQUE_DIR "/var/opt/hmi/data/rw/Plugins/BoostAndTorque"
const page_guard::Paths guard_paths = {
    BOOST_AND_TORQUE_DIR, BOOST_AND_TORQUE_DIR "/armed", BOOST_AND_TORQUE_DIR "/attempt",
    BOOST_AND_TORQUE_DIR "/attempt.tmp", BOOST_AND_TORQUE_DIR "/disabled", BOOST_AND_TORQUE_DIR "/disabled.tmp",
    RAM3_BOOST_PAGE_LOADED, "/fs/usb0/disable_aacp.txt", "/fs/usb1/disable_aacp.txt"
};
const char speed_path[] = BOOST_AND_TORQUE_DIR "/speed";
const char reader_path[] = BOOST_AND_TORQUE_DIR "/nbt_boost";
#undef BOOST_AND_TORQUE_DIR
const char log_path[] = RAM3_BOOST_PAGE_LOG;
inline void log(const char* message) { log(log_path, message); }

inline bool allow() {
    const char* decision;
    const bool allowed = page_guard::allow(guard_paths, decision);
    log(decision);
    return allowed;
}

inline void prove() {
    log(page_guard::prove(guard_paths) ? "proof: attempt removed" : "proof: unlink failed");
}
}
#endif
