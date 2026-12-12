// SPDX-License-Identifier: GPL-3.0-only
// launch iDrive helpers without inheriting graphics hooks or waiting for exit
#ifndef PLATFORM_IDRIVE_PAINTER_LAUNCH_HPP
#define PLATFORM_IDRIVE_PAINTER_LAUNCH_HPP
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <string.h>
#include <unistd.h>

namespace idrive_picture {
inline pid_t launch(char* path, char* const args[], const char* log, void (*note)(const char*)) {
    char libs[] = "LD_LIBRARY_PATH=/opt/sys/lib:/lib:/usr/lib:/boot/lib";
    char paths[] = "PATH=/bin:/usr/bin:/boot/bin";
    char* env[] = {libs, paths, 0};
    struct inheritance inh;
    memset(&inh, 0, sizeof inh);
    inh.flags = SPAWN_SETGROUP | SPAWN_SETSIGDEF | SPAWN_SETSIGMASK | SPAWN_NOZOMBIE;
    inh.pgroup = SPAWN_NEWPGROUP;
    sigfillset(&inh.sigdefault);
    sigemptyset(&inh.sigmask);
    const int fd = open(log, O_WRONLY | O_CREAT | O_APPEND, 0600);
    if (fd < 0) return -1;
    if (lseek(fd, 0, SEEK_END) > 262144) ftruncate(fd, 0);
    const int fds[] = {SPAWN_FDCLOSED, fd, fd};
    inh.flags |= SPAWN_EXPLICIT_SCHED;
    inh.policy = SCHED_RR;
    inh.param.sched_priority = 8;
    pid_t pid = spawn(path, 3, fds, &inh, args, env);
    if (pid < 0) {
        static bool logged;
        if (!logged) note("painter explicit scheduling failed, using inherited scheduling");
        logged = true;
        inh.flags &= ~SPAWN_EXPLICIT_SCHED;
        pid = spawn(path, 3, fds, &inh, args, env);
    }
    close(fd);
    return pid;
}

inline bool alive(pid_t pid) {
    return pid > 1 && kill(pid, 0) == 0;
}
}
#endif
