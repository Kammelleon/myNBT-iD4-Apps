// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// POSIX lock shared by diagnostic readers
#ifndef NBT_TUNNEL_LOCK_H
#define NBT_TUNNEL_LOCK_H

namespace nbt {
namespace tunnel {

enum { kLockWaitMs = 2000 };

class ReaderLock {
public:
    enum Result { Held, Busy, Error, Waiting };
    explicit ReaderLock(const char* path) : path_(path), fd_(-1) {}
    ~ReaderLock();
    Result tryAcquire();
    Result waitUntil(long long now_ms, long long deadline_ms);
    bool held() const;

private:
    ReaderLock(const ReaderLock&);
    ReaderLock& operator=(const ReaderLock&);
    const char* path_;
    int fd_;
};

}
}
#endif
