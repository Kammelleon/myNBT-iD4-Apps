// SPDX-License-Identifier: GPL-3.0-only
// read the fault memory of the control units once, write the list for the page and exit
#include "apps/fault-codes/ram_files.h"
#include "apps/fault-codes/reader/sweep.hpp"
#include "apps/fault-codes/reader/tunnel.hpp"
#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>

namespace {

enum { limit_s = 60, link_ms = 5000, target_ms = 3000, max_units = 16 };

// DME, transmission and DSC
const unsigned default_units[] = {0x12, 0x18, 0x29};

struct Asker {
    faults::Tunnel& tunnel;
    faults::Reply operator()(unsigned ecu) { return tunnel.ask(ecu); }
};

bool unit(const char* text, unsigned& value) {
    char* end;
    errno = 0;
    const unsigned long n = strtoul(text, &end, 16);
    if (errno || !*text || *end || n == 0 || n > 0xFF) return false;
    value = n;
    return true;
}

// --ecu HEX, any number of times, replaces the default units
int parse(int argc, char** argv, unsigned* units, size_t& count) {
    count = 0;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--ecu") || ++i == argc || count == max_units || !unit(argv[i], units[count])) return 2;
        ++count;
    }
    if (!count)
        for (; count < sizeof default_units / sizeof default_units[0]; ++count) units[count] = default_units[count];
    return 0;
}

int connect(faults::Tunnel& tunnel) {
    if (!tunnel.start()) return 3;
    for (unsigned waited = 0; !tunnel.up(); waited += 20) {
        if (waited >= link_ms || tunnel.lost()) return 3;
        usleep(20000);
    }
    for (unsigned waited = 0; !tunnel.target(); waited += 20) {
        if (waited >= target_ms || tunnel.lost()) return 4;
        usleep(20000);
    }
    return 0;
}

bool lockReader() {
    const int fd = open(RAM3_FAULTS_LOCK, O_WRONLY | O_CREAT, 0644);
    if (fd < 0) return false;
    struct flock lock;
    memset(&lock, 0, sizeof lock);
    lock.l_type = F_WRLCK;
    return fcntl(fd, F_SETLK, &lock) != -1;
}

}

int main(int argc, char** argv) {
    unsigned units[max_units];
    size_t count;
    if (parse(argc, argv, units, count)) {
        fputs("usage: nbt_faults [--ecu HEX ...]\n", stderr);
        return 2;
    }
    // the default action of the alarm ends the process, also when a DSI call blocks
    alarm(limit_s);
    signal(SIGPIPE, SIG_IGN);
    if (!lockReader()) {
        fputs("nbt_faults: another reader is running\n", stderr);
        return 5;
    }
    static faults::Tunnel tunnel;
    int status = connect(tunnel);
    if (status) {
        fprintf(stderr, "nbt_faults: %s\n", status == 3 ? "no MOST link" : "tunnel 06F0 absent from the registry");
        faults::giveUp(units, count, RAM3_FAULTS_RECORD);
    } else {
        Asker ask = {tunnel};
        status = faults::sweep(ask, units, count, RAM3_FAULTS_RECORD, stderr);
        if (status) fprintf(stderr, "nbt_faults: sweep ended with %d\n", status);
    }
    // DSI retains callbacks until process exit
    _exit(status);
}
