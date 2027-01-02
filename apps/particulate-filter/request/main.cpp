// SPDX-License-Identifier: GPL-3.0-only
// nbt_dpfreq <until_ms> <id>: ask for one regeneration and leave the outcome for the page
#include "apps/particulate-filter/ram_files.h"
#include "apps/particulate-filter/request/operation.hpp"
#include "platform/unit-tunnel/unit-tunnel.hpp"
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

namespace {
using page_runtime::now_ms;
enum { lock_wait_ms = 1500, link_ms = 4000, limit_s = 30, again_ms = 600000, gap_ms = 50 };

volatile int cancelled;
uint64_t send_until_ms;
const pid_t page_process = getppid();

void cancel(int) { cancelled = 1; }

struct Tunnelled : particulate_request::Link {
    unit_tunnel::Tunnel& tunnel;
    explicit Tunnelled(unit_tunnel::Tunnel& t) : tunnel(t) {}
    unit_tunnel::Answer ask(const unit_tunnel::Question& q, uint64_t until_ms, unit_tunnel::Permit permit) {
        const unit_tunnel::Answer answer = tunnel.ask(q, until_ms, permit);
        usleep(gap_ms * 1000);
        return answer;
    }
};

bool number(const char* text, uint64_t& value) {
    if (!*text || strspn(text, "0123456789") != strlen(text) || strlen(text) > 18) return false;
    value = strtoull(text, NULL, 10);
    return true;
}

// the lock of every diagnostic reader; the page's own one is about to end
bool lockTunnel() {
    const int fd = open(RAM3_FILTER_LOCK, O_WRONLY | O_CREAT, 0644);
    if (fd < 0) return false;
    struct flock lock;
    memset(&lock, 0, sizeof lock);
    lock.l_type = F_WRLCK;
    const uint64_t until = now_ms() + lock_wait_ms;
    while (fcntl(fd, F_SETLK, &lock) == -1) {
        if (now_ms() >= until || cancelled) return false;
        usleep(50000);
    }
    return true;
}

bool write(const char* path, const char* text) {
    char fresh[96];
    snprintf(fresh, sizeof fresh, "%s.new", path);
    const int fd = open(fresh, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    const int size = int(strlen(text));
    const bool written = ::write(fd, text, size) == size;
    return close(fd) == 0 && written && rename(fresh, path) == 0;
}

// asked right before the write: the time is noted first, so a program that dies while sending has left it
bool wanted() {
    if (cancelled || getppid() != page_process || now_ms() >= send_until_ms) return false;
    char text[32];
    snprintf(text, sizeof text, "%llu", (unsigned long long)now_ms());
    return write(RAM3_FILTER_ASKED, text);
}

// the monotonic time of the last request that may have reached the unit; the RAM disk forgets it with a restart
bool askedLately() {
    char text[32] = "";
    const int fd = open(RAM3_FILTER_ASKED, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return false;
    const ssize_t used = read(fd, text, sizeof text - 1);
    close(fd);
    return used > 0 && now_ms() < strtoull(text, NULL, 10) + again_ms;
}

int finish(const char* id, const std::string& outcome) {
    char line[96];
    snprintf(line, sizeof line, "%s %s\n", id, outcome.c_str());
    fprintf(stderr, "nbt_dpfreq at=%llu outcome=%s\n", (unsigned long long)now_ms(), outcome.c_str());
    return write(RAM3_FILTER_OUTCOME, line) ? 0 : 1;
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
}

int main(int argc, char** argv) {
    uint64_t until, id;
    if (argc != 3 || !number(argv[1], until) || !number(argv[2], id)) return 2;
    // the default action of the alarm ends the process, also when a DSI call blocks
    alarm(limit_s);
    if (!setup()) return finish(argv[2], "no-start");
    if (!lockTunnel()) return finish(argv[2], cancelled ? "cancelled" : "busy");
    if (askedLately()) return finish(argv[2], "recent");
    static unit_tunnel::Tunnel tunnel("NBTPROJ_DPFREQ");
    const uint64_t link_until = now_ms() + link_ms;
    // from here on DSI callbacks and the sending thread use the tunnel until the process is gone
    if (!tunnel.open(until < link_until ? until : link_until)) _exit(finish(argv[2], "no-link"));
    send_until_ms = until;
    Tunnelled link(tunnel);
    const std::string outcome = particulate_request::run(link, until, &wanted);
    const int code = finish(argv[2], outcome);
    // the lock is kept while a late answer could reach the next program
    while (now_ms() < tunnel.quietFrom()) usleep(50000);
    _exit(code);
}
