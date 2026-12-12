// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// check reader locking against a second process
#include "platform/most-dsi/tunnel/lock/lock.h"
#include <assert.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

using nbt::tunnel::ReaderLock;

int main() {
    const char* path = "gearbox.lock";
    int release[2], ready[2];
    assert(pipe(release) == 0 && pipe(ready) == 0);
    const pid_t child = fork();
    assert(child >= 0);
    if (!child) {
        ReaderLock owner(path);
        assert(owner.tryAcquire() == ReaderLock::Held);
        assert(write(ready[1], "x", 1) == 1);
        char message;
        assert(read(release[0], &message, 1) == 1);
        _exit(0);
    }

    char message;
    assert(read(ready[0], &message, 1) == 1);
    ReaderLock contender(path);
    assert(contender.waitUntil(0, 2000) == ReaderLock::Waiting);
    assert(contender.waitUntil(1999, 2000) == ReaderLock::Waiting);
    assert(contender.waitUntil(2000, 2000) == ReaderLock::Busy);
    assert(write(release[1], "x", 1) == 1);
    int status;
    assert(waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0);
    assert(contender.waitUntil(1999, 2000) == ReaderLock::Held && contender.held());
    assert(unlink(path) == 0 && !contender.held());
    ReaderLock replacement(path);
    assert(replacement.tryAcquire() == ReaderLock::Held);
    assert(!contender.held() && unlink(path) == 0);
    puts("reader POSIX lock exclusion, time limit and replacement passed");
}
