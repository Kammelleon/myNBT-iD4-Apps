// SPDX-License-Identifier: GPL-3.0-only
// <program> <command>|look <until_ms> <id>: send one request of the app or read the active setting, for the page
#include "platform/engine-control/operation.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <signal.h>
#include <stdlib.h>
#include <string.h>

namespace {
using page_runtime::now_ms;
enum { lock_wait_ms = 1500, link_ms = 4000, limit_s = 30 };

void cancel(int) { engine_control::cancelled = 1; }

bool number(const char* text, uint64_t& value) {
    if (!*text || strspn(text, "0123456789") != strlen(text) || strlen(text) > 18) return false;
    value = strtoull(text, NULL, 10);
    return true;
}

// the lock of every diagnostic reader; the page's own one is about to end
bool lockTunnel() {
    const int fd = open(engine_control::app.lock, O_WRONLY | O_CREAT, 0644);
    if (fd < 0) return false;
    struct flock lock;
    memset(&lock, 0, sizeof lock);
    lock.l_type = F_WRLCK;
    const uint64_t until = now_ms() + lock_wait_ms;
    while (fcntl(fd, F_SETLK, &lock) == -1) {
        if (now_ms() >= until || engine_control::cancelled) return false;
        usleep(50000);
    }
    return true;
}

bool publish(const char* id, const char* outcome) {
    char line[96], fresh[80];
    const int size = snprintf(line, sizeof line, "%s %s\n", id, outcome);
    snprintf(fresh, sizeof fresh, "%s.new", engine_control::app.outcome);
    const int fd = open(fresh, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    const bool written = size > 0 && size < int(sizeof line) && write(fd, line, size) == size;
    return close(fd) == 0 && written && rename(fresh, engine_control::app.outcome) == 0;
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
    fprintf(stderr, "%s at=%u.%03u outcome=%s\n", engine_control::app.client, unsigned(now / 1000),
            unsigned(now % 1000), outcome.c_str());
    return publish(id, outcome.c_str()) ? 0 : 1;
}
}

bool known(const char* command) {
    return engine_control::find(command, 0) || (engine_control::app.active && !strcmp(command, "look"));
}

int main(int argc, char** argv) {
    uint64_t until, id;
    if (argc != 4 || !known(argv[1]) || !number(argv[2], until) || !number(argv[3], id)) return 2;
    // the default action of the alarm ends the process, also when a DSI call blocks
    alarm(limit_s);
    if (!setup()) return finish(argv[3], "no-start");
    if (!lockTunnel()) return finish(argv[3], engine_control::cancelled ? "cancelled" : "busy");
    static unit_tunnel::Tunnel tunnel(engine_control::app.client);
    const uint64_t link_until = now_ms() + link_ms;
    // from here on DSI callbacks and the sending thread use the tunnel until the process is gone
    if (!tunnel.open(until < link_until ? until : link_until)) _exit(finish(argv[3], "no-link"));
    engine_control::Operation operation(tunnel, argv[1], until);
    const std::string outcome = operation.run();
    int code = finish(argv[3], outcome);
    const std::string last = operation.end(outcome, limit_s);
    if (!last.empty()) code = finish(argv[3], last);
    // the lock is kept while a late answer could reach the next program
    while (now_ms() < tunnel.quietFrom()) usleep(50000);
    _exit(code);
}
