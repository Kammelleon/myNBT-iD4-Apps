// SPDX-License-Identifier: GPL-3.0-only
// a Sport page with simulated elapsed time for task and popup tests
#ifndef PLATFORM_SPORT_PAGE_TEST_TIMED_PAGE_HOST_HPP
#define PLATFORM_SPORT_PAGE_TEST_TIMED_PAGE_HOST_HPP
#include "platform/sport-page/test_hmi_host.hpp"
namespace page_runtime {
static uint64_t simulated_ms = 1000;
static uint64_t testTime() { return simulated_ms; }
}
#define now_ms testTime
#include "platform/sport-page/page.cpp"
#include "platform/sport-page/visit.cpp"
#include "platform/sport-page/subscriptions.cpp"
#include "platform/sport-page/reports.cpp"
#include "platform/sport-page/tick.cpp"
#include "platform/sport-page/task.cpp"
#include "platform/sport-page/popup.cpp"
#include "platform/sport-page/settings.cpp"
#undef now_ms
#endif
