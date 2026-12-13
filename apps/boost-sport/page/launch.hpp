// SPDX-License-Identifier: GPL-3.0-only
// the reader runs in independent process groups without inherited HMI graphics hooks
#ifndef APPS_BOOST_SPORT_PAGE_LAUNCH_HPP
#define APPS_BOOST_SPORT_PAGE_LAUNCH_HPP
#include "apps/boost-sport/page/session.hpp"
#include <signal.h>
#include <spawn.h>
#include <string.h>

namespace sport_page {
inline pid_t launch() {
    char path[] = SPORT_HOME "/nbt_sport";
    char* args[] = {path, 0};
    char libs[] = "LD_LIBRARY_PATH=/opt/sys/lib:/lib:/usr/lib:/boot/lib";
    char paths[] = "PATH=/bin:/usr/bin:/boot/bin";
    char* env[] = {libs, paths, 0};
    struct inheritance inh;
    memset(&inh, 0, sizeof inh);
    inh.flags = SPAWN_SETGROUP | SPAWN_SETSIGDEF | SPAWN_SETSIGMASK | SPAWN_NOZOMBIE;
    inh.pgroup = SPAWN_NEWPGROUP;
    sigfillset(&inh.sigdefault);
    sigemptyset(&inh.sigmask);
    const int fd = open(RAM3_SPORT_READER_LOG, O_WRONLY | O_CREAT | O_APPEND, 0600);
    if (fd < 0) return -1;
    if (lseek(fd, 0, SEEK_END) > 262144) ftruncate(fd, 0);
    const int fds[] = {SPAWN_FDCLOSED, fd, fd};
    const pid_t pid = spawn(path, 3, fds, &inh, args, env);
    close(fd);
    return pid;
}
inline bool alive(pid_t pid) {
    return pid > 1 && kill(pid, 0) == 0;
}
}
#endif
