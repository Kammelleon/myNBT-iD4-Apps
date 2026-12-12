// SPDX-License-Identifier: GPL-3.0-only
// helpers run in independent process groups without inherited HMI graphics hooks
#ifndef APPS_BOOST_SPORT_PAGE_LAUNCH_HPP
#define APPS_BOOST_SPORT_PAGE_LAUNCH_HPP
#include "apps/boost-sport/page/session.hpp"
#include <signal.h>
#include <spawn.h>
#include <string.h>

namespace sport_page {
inline pid_t launch(bool panel) {
    char app[] = SPORT_HOME "/sport_panel", reader[] = SPORT_HOME "/nbt_sport";
    char* path = panel ? app : reader;
    char parent[24];
    snprintf(parent, sizeof parent, "%d", int(getpid()));
    char* args[] = {path, panel ? parent : 0, 0};
    char libs[] = "LD_LIBRARY_PATH=/opt/sys/lib:/lib:/usr/lib:/boot/lib";
    char paths[] = "PATH=/bin:/usr/bin:/boot/bin";
    char* env[] = {libs, paths, 0};
    struct inheritance inh;
    memset(&inh, 0, sizeof inh);
    inh.flags = SPAWN_SETGROUP | SPAWN_SETSIGDEF | SPAWN_SETSIGMASK | SPAWN_NOZOMBIE;
    inh.pgroup = SPAWN_NEWPGROUP;
    sigfillset(&inh.sigdefault);
    sigemptyset(&inh.sigmask);
    const int fd = open(panel ? RAM3_SPORT_PANEL_LOG : RAM3_SPORT_READER_LOG, O_WRONLY | O_CREAT | O_APPEND, 0600);
    if (fd < 0) return -1;
    if (lseek(fd, 0, SEEK_END) > 262144) ftruncate(fd, 0);
    const int fds[] = {SPAWN_FDCLOSED, fd, fd};
    pid_t pid = -1;
    if (panel) {
        inh.flags |= SPAWN_EXPLICIT_SCHED;
        inh.policy = SCHED_RR;
        inh.param.sched_priority = 8;
        pid = spawn(path, 3, fds, &inh, args, env);
        if (pid < 0) {
            static bool logged;
            if (!logged) note("painter explicit scheduling failed, using inherited scheduling");
            logged = true;
            inh.flags &= ~SPAWN_EXPLICIT_SCHED;
        }
    }
    if (pid < 0) pid = spawn(path, 3, fds, &inh, args, env);
    close(fd);
    return pid;
}
inline bool alive(pid_t pid) {
    return pid > 1 && kill(pid, 0) == 0;
}
}
#endif
