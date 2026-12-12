// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// compatible whole-file write lock for diagnostic readers
#include "platform/most-dsi/tunnel/lock/lock.h"
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

namespace nbt {
namespace tunnel {

ReaderLock::~ReaderLock() { if (fd_ >= 0) close(fd_); }

ReaderLock::Result ReaderLock::waitUntil(long long now_ms, long long deadline_ms) {
    if (now_ms >= deadline_ms) return Busy;
    const Result result = tryAcquire();
    return result == Busy ? Waiting : result;
}

ReaderLock::Result ReaderLock::tryAcquire() {
    if (fd_ >= 0) return held() ? Held : Error;
    fd_ = open(path_, O_WRONLY | O_CREAT, 0644);
    if (fd_ < 0) return errno == EINTR ? Busy : Error;
    struct flock lock;
    memset(&lock, 0, sizeof lock);
    lock.l_type = F_WRLCK;
    lock.l_whence = SEEK_SET;
    if (fcntl(fd_, F_SETLK, &lock) != -1) return held() ? Held : Error;

    const int error = errno;
    close(fd_);
    fd_ = -1;
    return error == EACCES || error == EAGAIN || error == EINTR ? Busy : Error;
}

bool ReaderLock::held() const {
    struct stat locked, current;
    return fd_ >= 0 && fstat(fd_, &locked) == 0 && stat(path_, &current) == 0 &&
           locked.st_dev == current.st_dev && locked.st_ino == current.st_ino;
}

}
}
