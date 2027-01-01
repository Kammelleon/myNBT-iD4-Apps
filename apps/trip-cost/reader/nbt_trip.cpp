// SPDX-License-Identifier: GPL-3.0-only
// ask the instrument cluster once for the trip distance, write it for the page and exit
#include "apps/trip-cost/distance_record.hpp"
#include "apps/trip-cost/ram_files.h"
#include "platform/most-dsi/most/client.hpp"
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

namespace most = nbt::most;

namespace {
enum { asks = 3, reply_ms = 2000, link_ms = 5000, limit_s = 15 };

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
int answer = -1;

uint64_t now() {
    timespec time = {0, 0};
    clock_gettime(CLOCK_MONOTONIC, &time);
    return uint64_t(time.tv_sec) * 1000 + unsigned(time.tv_nsec) / 1000000;
}

void receive(const most::View& m, void*) {
    if (m.src != cost::cluster) return;
    const int km = cost::distance(m.data, m.len);
    pthread_mutex_lock(&lock);
    if (km >= 0) answer = km;
    pthread_mutex_unlock(&lock);
}

int answered() {
    pthread_mutex_lock(&lock);
    const int km = answer;
    pthread_mutex_unlock(&lock);
    return km;
}

bool ask(most::Client& client) {
    most::Msg m;
    m.txType = 0; m.varTag = 1; m.varVal = 0; m.hdrTag = 0xFFFF;
    m.src = 0; m.dst = cost::cluster; m.fblock = cost::block; m.inst = cost::instance;
    m.fkt = cost::travel_data; m.opType = cost::get;
    return client.send(m);
}

bool publish(int km) {
    char line[40];
    const int size = cost::format(line, sizeof line, now(), km);
    if (size <= 0 || size >= int(sizeof line)) return false;
    const int fd = open(RAM3_COST_DISTANCE ".new", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    const bool written = write(fd, line, size) == size;
    return close(fd) == 0 && written && rename(RAM3_COST_DISTANCE ".new", RAM3_COST_DISTANCE) == 0;
}

const char* run(most::Client& client) {
    if (!client.addDevCtrl(cost::block << 8 | cost::instance) ||
        !client.addRoute(cost::block, cost::instance, cost::travel_data, cost::status, &receive, NULL) ||
        !client.start("NBTPROJ_COST")) return "no MOST client";
    for (unsigned waited = 0; client.state() != most::kUp; waited += 20) {
        if (waited >= link_ms) return "no MOST link";
        usleep(20000);
    }
    for (unsigned i = 0; i < asks; ++i) {
        if (!ask(client)) return "request not sent";
        for (unsigned waited = 0; waited < reply_ms && answered() < 0; waited += 20) usleep(20000);
        if (answered() >= 0) return publish(answered()) ? NULL : "distance not written";
    }
    return "no answer from the cluster";
}
}

int main() {
    // the default action of the alarm ends the process, also when a DSI call blocks
    alarm(limit_s);
    signal(SIGPIPE, SIG_IGN);
    const int sink = open("/dev/null", O_WRONLY);
    if (sink < 0 || dup2(sink, STDOUT_FILENO) < 0) return 1;
    static most::Client client;
    const char* error = run(client);
    if (error) fprintf(stderr, "nbt_trip %s\n", error);
    else fputs("nbt_trip distance received\n", stderr);
    // DSI retains callbacks until process exit
    _exit(error != NULL);
}
