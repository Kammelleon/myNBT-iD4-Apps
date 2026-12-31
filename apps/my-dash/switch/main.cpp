// SPDX-License-Identifier: GPL-3.0-only
// nbt_switch map|flap|cooling|drive|look <value> <until_ms> <id>: set one once and write the result; look only reads
#include "apps/my-dash/choices.hpp"
#include "apps/my-dash/home.h"
#include "apps/my-dash/ram_files.h"
#include "apps/my-dash/switch/operation.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <signal.h>
#include <stdlib.h>
#include <string.h>

namespace {
using page_runtime::now_ms;
enum { lock_wait_ms = 1500, link_ms = 4000, limit_s = 30 };

void cancel(int) { dash::cancelled = 1; }

bool number(const char* text, uint64_t& value) {
    if (!*text || strspn(text, "0123456789") != strlen(text) || strlen(text) > 18) return false;
    value = strtoull(text, NULL, 10);
    return true;
}

// the lock of every diagnostic reader; the page's own one is about to end
bool lockTunnel() {
    const int fd = open(RAM3_DASH_LOCK, O_WRONLY | O_CREAT, 0644);
    if (fd < 0) return false;
    struct flock lock;
    memset(&lock, 0, sizeof lock);
    lock.l_type = F_WRLCK;
    const uint64_t until = now_ms() + lock_wait_ms;
    while (fcntl(fd, F_SETLK, &lock) == -1) {
        if (now_ms() >= until || dash::cancelled) return false;
        usleep(50000);
    }
    return true;
}

// The page stays loaded until the restart that ends a removal, and nothing would undo a setting after it. Looked at
// once the tunnel's lock is held here.
bool managerAtWork() { return !access(RAM3_DASH_MANAGER, F_OK) || access(DASH_ARMED, F_OK); }

bool publish(const char* id, const char* outcome) {
    char line[96];
    const int size = snprintf(line, sizeof line, "%s %s\n", id, outcome);
    const int fd = open(RAM3_DASH_OUTCOME ".new", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    const bool written = size > 0 && size < int(sizeof line) && write(fd, line, size) == size;
    return close(fd) == 0 && written && rename(RAM3_DASH_OUTCOME ".new", RAM3_DASH_OUTCOME) == 0;
}

// standard output belongs to the MOST client; the log goes to standard error
bool setup() {
    struct sigaction action;
    memset(&action, 0, sizeof action);
    action.sa_handler = &cancel;
    const int sink = open("/dev/null", O_WRONLY);
    return sink >= 0 && dup2(sink, STDOUT_FILENO) >= 0 && !sigaction(SIGTERM, &action, NULL) &&
           signal(SIGPIPE, SIG_IGN) != SIG_ERR;
}

enum Setting { map, flap, cooling, drive, look, settings };

// the setting with this name, when it has the value
Setting settingOf(const char* name, unsigned value) {
    static const struct { const char* name; unsigned values; } all[settings] = {
        {"map", dash::maps}, {"flap", 3}, {"cooling", 2}, {"drive", 3}, {"look", 1}};
    for (unsigned i = 0; i < settings; ++i)
        if (!strcmp(name, all[i].name) && value < all[i].values) return Setting(i);
    return settings;
}

std::string run(dash::Operation& operation, Setting setting, unsigned value) {
    if (setting == map) return operation.setMap(value);
    if (setting == flap) return operation.setFlap(dash::Flap(value));
    if (setting == look) return operation.lookAtMap();
    if (setting == cooling) return operation.setCooling(dash::Cooling(value));
    return operation.setDrive(dash::Drive(value));
}

int finish(const char* id, const std::string& outcome) {
    const uint64_t now = now_ms();
    fprintf(stderr, "nbt_switch at=%u.%03u outcome=%s\n", unsigned(now / 1000), unsigned(now % 1000), outcome.c_str());
    return publish(id, outcome.c_str()) ? 0 : 1;
}
}

int main(int argc, char** argv) {
    uint64_t until, id;
    if (argc != 5 || strlen(argv[2]) != 1 || !number(argv[3], until) || !number(argv[4], id)) return 2;
    // zero is what the car does by itself: map 1, the automatic flap, normal cooling and all-wheel drive
    const unsigned value = unsigned(argv[2][0] - '0');
    const Setting setting = settingOf(argv[1], value);
    if (setting == settings) return 2;
    // the default action of the alarm ends the process, also when a DSI call blocks
    alarm(limit_s);
    const dash::Choices choices = dash::readChoices(DASH_TABLES);
    if (!setup()) return finish(argv[4], "no-start");
    const bool chosen = setting == drive ? choices.drive : setting == cooling ? choices.cooling : choices.mhd;
    if (!chosen) return finish(argv[4], "not-set-up");
    if (!lockTunnel()) return finish(argv[4], dash::cancelled ? "cancelled" : "busy");
    if (value && managerAtWork()) return finish(argv[4], "blocked-manager");
    static dash::Tunnel tunnel;
    const uint64_t link_until = now_ms() + link_ms;
    // from here on DSI callbacks and the sending thread use the tunnel until the process is gone
    if (!tunnel.open(until < link_until ? until : link_until)) _exit(finish(argv[4], "no-link"));
    dash::Operation operation(tunnel, until);
    const int code = finish(argv[4], run(operation, setting, value));
    // the lock is kept while a late answer could reach the next program
    while (now_ms() < tunnel.quietFrom()) usleep(50000);
    _exit(code);
}
