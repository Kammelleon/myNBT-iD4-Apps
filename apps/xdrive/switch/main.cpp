// SPDX-License-Identifier: GPL-3.0-only
// nbt_xdrive on|off|check <until_ms> <id> [manual]: change the transfer case function once or only read
#include "apps/xdrive/home.h"
#include "apps/xdrive/ram_files.h"
#include "apps/xdrive/switch/check.hpp"
#include "apps/xdrive/switch/operation.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <signal.h>
#include <stdlib.h>
#include <string.h>

namespace {
using page_runtime::now_ms;
enum { lock_wait_ms = 1500, link_ms = 4000, limit_s = 30 };

void cancel(int) { xdrive::cancelled = 1; }

bool number(const char* text, uint64_t& value) {
    if (!*text || strspn(text, "0123456789") != strlen(text) || strlen(text) > 18) return false;
    value = strtoull(text, NULL, 10);
    return true;
}

// the lock of every diagnostic reader; the page's own one is about to end
bool lockTunnel() {
    const int fd = open(RAM3_XDRIVE_LOCK, O_WRONLY | O_CREAT, 0644);
    if (fd < 0) return false;
    struct flock lock;
    memset(&lock, 0, sizeof lock);
    lock.l_type = F_WRLCK;
    const uint64_t until = now_ms() + lock_wait_ms;
    while (fcntl(fd, F_SETLK, &lock) == -1) {
        if (now_ms() >= until || xdrive::cancelled) return false;
        usleep(50000);
    }
    return true;
}

// The page stays loaded until the restart that ends a removal, and nothing would switch xDrive on after it. The
// Manager reads the function under the tunnel's lock, so this is looked at once that lock is held here.
bool managerAtWork() { return !access(RAM3_XDRIVE_MANAGER, F_OK) || access(XDRIVE_ARMED, F_OK); }

bool publish(const char* id, const char* outcome) {
    char line[96];
    const int size = snprintf(line, sizeof line, "%s %s\n", id, outcome);
    const int fd = open(RAM3_XDRIVE_OUTCOME ".new", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    const bool written = size > 0 && size < int(sizeof line) && write(fd, line, size) == size;
    return close(fd) == 0 && written && rename(RAM3_XDRIVE_OUTCOME ".new", RAM3_XDRIVE_OUTCOME) == 0;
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

int finish(const char* id, const std::string& outcome) {
    const uint64_t now = now_ms();
    fprintf(stderr, "nbt_xdrive at=%u.%03u outcome=%s\n", unsigned(now / 1000), unsigned(now % 1000), outcome.c_str());
    return publish(id, outcome.c_str()) ? 0 : 1;
}
}

int main(int argc, char** argv) {
    uint64_t until, id;
    const bool manual = argc == 5 && !strcmp(argv[4], "manual");
    if ((argc != 4 && !manual) || !number(argv[2], until) || !number(argv[3], id)) return 2;
    const bool on = !strcmp(argv[1], "on"), off = !strcmp(argv[1], "off");
    if (!on && !off && strcmp(argv[1], "check")) return 2;
    // the default action of the alarm ends the process, also when a DSI call blocks
    alarm(limit_s);
    if (!setup()) return finish(argv[3], "no-start");
    if (!lockTunnel()) return finish(argv[3], xdrive::cancelled ? "cancelled" : "busy");
    if (off && managerAtWork()) return finish(argv[3], "blocked-manager");
    static xdrive::Tunnel tunnel("NBTPROJ_XSWITCH");
    const uint64_t link_until = now_ms() + link_ms;
    // from here on DSI callbacks and the sending thread use the tunnel until the process is gone
    if (!tunnel.open(until < link_until ? until : link_until)) _exit(finish(argv[3], "no-link"));
    int code;
    if (on || off) {
        xdrive::Operation operation(tunnel, on, until, manual);
        code = finish(argv[3], operation.run());
        operation.inspect();
    } else {
        code = finish(argv[3], xdrive::check(tunnel));
    }
    // the lock is kept while a late answer could reach the next program
    while (now_ms() < tunnel.quietFrom()) usleep(50000);
    _exit(code);
}
