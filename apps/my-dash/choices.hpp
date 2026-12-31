// SPDX-License-Identifier: GPL-3.0-only
// what the owner chose at the install: the tuning tools, without which a button sends nothing, and a manual gearbox
#ifndef APPS_MY_DASH_CHOICES_HPP
#define APPS_MY_DASH_CHOICES_HPP
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

namespace dash {
struct Choices {
    bool mhd, drive;  // MHD+ for the map and the exhaust flap, xDelete Live for the drive
    bool manual;      // a manual gearbox, which reports no temperature
    bool diesel;      // the chosen engine table is a diesel's
    bool cooling;     // an MHD+ tune that has maximum cooling, which not all have
    explicit Choices(bool e = false, bool d = false, bool m = false, bool dsl = false,
                     bool c = false)
        : mhd(e), drive(d), manual(m), diesel(dsl), cooling(c) {}
};

// the file the Manager writes next to the channels, one line of JSON; a missing or odd one turns all off
inline Choices readChoices(const char* path) {
    char text[256];
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return Choices();
    const ssize_t size = read(fd, text, sizeof text);
    close(fd);
    if (size <= 0 || size >= ssize_t(sizeof text)) return Choices();
    text[size] = 0;
    return Choices(strstr(text, "\"flap_control\":\"mhd\"") != NULL,
                   strstr(text, "\"drive_control\":\"xdelete\"") != NULL,
                   strstr(text, "\"18\":\"manual\"") != NULL,
                   strstr(text, "\"engine\":\"diesel\"") != NULL,
                   strstr(text, "\"cooling_control\":\"mhd\"") != NULL);
}
}
#endif
