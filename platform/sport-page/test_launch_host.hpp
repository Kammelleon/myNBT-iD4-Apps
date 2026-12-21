// SPDX-License-Identifier: GPL-3.0-only
// pretend processes in place of the reader, an app's program and a screen's task
#ifndef PLATFORM_SPORT_PAGE_TEST_LAUNCH_HOST_HPP
#define PLATFORM_SPORT_PAGE_TEST_LAUNCH_HOST_HPP
#include "platform/sport-page/sport-page.hpp"

namespace sport_page {
static unsigned readers, programs;
static pid_t launch(const char* program) {
    ++(program == files.reader ? readers : programs);
    return 9;
}
static bool running, taskRunning, keepsReading;
static unsigned tasks, ended;
static const char* const* taskArgs;
enum { taskPid = 77 };
static pid_t launch(const char* const* args) {
    ++tasks;
    taskArgs = args;
    taskRunning = true;
    return taskPid;
}
static void end(pid_t pid) {
    ++ended;
    if (pid != taskPid) running = running && keepsReading;
}
static bool alive(pid_t pid) { return pid == taskPid ? taskRunning : pid > 1 && running; }
}
#endif
