// SPDX-License-Identifier: GPL-3.0-only
// the link to the head unit's MOST server: the newer version first, the one of 2012 when that stays silent
#include "platform/most-dsi/most/client.hpp"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

using namespace nbt;
using namespace nbt::most;

// a server lets in every client that asks for its own minor version or a lower one
static struct Server {
    int minor;
    unsigned delay_ms;
    int asked[4], opens, registrations, messages;
    DsiClient* sender;
    DsiClient::AttachedCb attach[2];
    DsiClient::DetachedCb detach[2];
    DsiClient::DataCb data[2];
    DsiClient* clients[2];
    void* users[2];
    pthread_t threads[2];
    int started;
} server;

static unsigned ms() {
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return unsigned(t.tv_sec * 1000 + t.tv_nsec / 1000000);
}

static void* letIn(void* index) {
    const size_t i = reinterpret_cast<size_t>(index);
    usleep(server.delay_ms * 1000);
    server.attach[i](server.clients[i], server.users[i]);
    return NULL;
}

namespace nbt {
DsiClient::DsiClient()
    : attachedCb_(NULL), dataCb_(NULL), detachedCb_(NULL), user_(NULL), gate_(NULL), withheld_(false) {}
void DsiClient::putString(std::vector<uint8_t>&, const char*) {}
bool DsiClient::setNotification(uint32_t) { return true; }
void DsiClient::setCallbacks(AttachedCb a, DataCb d, void* user) { attachedCb_ = a; dataCb_ = d; user_ = user; }
bool DsiClient::open(const char*, const char*, int, int minor) {
    const int i = server.opens++;
    server.asked[i] = minor;
    server.clients[i] = this;
    server.attach[i] = attachedCb_;
    server.detach[i] = detachedCb_;
    server.data[i] = dataCb_;
    server.users[i] = user_;
    if (minor > server.minor) return true;
    if (pthread_create(&server.threads[server.started], NULL, letIn, reinterpret_cast<void*>(size_t(i)))) return false;
    ++server.started;
    return true;
}
bool DsiClient::sendRequest(uint32_t id, const std::vector<uint8_t>&) {
    const uint8_t client[] = {7, 0, 0, 0, 0x63, 0x20};
    if (id == kReqRegisterClient) {
        ++server.registrations;
        dataCb_(this, 0, kInfoClientResponse, 0, client, sizeof client, user_);
    }
    if (id == kReqProcessMessage) ++server.messages, server.sender = this;
    return passes();
}
}

static void none(const View&, void*) {}

struct Link {
    Client client;
    unsigned took_ms;

    Link(int minor, unsigned delay_ms = 0) {
        server = Server();
        server.minor = minor;
        server.delay_ms = delay_ms;
        assert(client.addRoute(6, 0xF0, 0x50, kAny, &none, NULL));
        const unsigned from = ms();
        assert(client.start("TEST"));
        took_ms = ms() - from;
        for (int i = 0; i < server.started; ++i) assert(!pthread_join(server.threads[i], NULL));
    }
    // exactly one registration, and a message leaves through the client that was let in
    bool talks(int index) {
        const Msg m = Msg();
        return client.state() == kUp && server.registrations == 1 && client.send(m) && server.messages == 1 &&
               server.sender == server.clients[index];
    }
};

static bool closed;
static bool mayLeave() { return !closed; }

static void ignoreOther(Link& link, int other) {
    DsiClient* client = server.clients[other];
    void* user = server.users[other];
    const uint8_t wrong[] = {8, 0, 0, 0, 0x64, 0x20};
    server.data[other](client, 0, kInfoClientResponse, 0, wrong, sizeof wrong, user);
    server.detach[other](client, user);
    assert(link.client.deviceId() == 0x2063 && link.talks(1 - other));
}

int main() {
    unsetenv("NBT_MOST_MINOR");
    Link newer(4, 30);
    assert(newer.talks(0) && server.opens == 1 && server.asked[0] == 4 && newer.took_ms < 300);

    Link older(3, 30);
    assert(server.opens == 2 && server.asked[0] == 4 && server.asked[1] == 3);
    assert(older.took_ms >= 1000 && older.took_ms < 1300);
    server.attach[0](server.clients[0], server.users[0]);
    ignoreOther(older, 0);
    // the last look before a message leaves counts for the older one too
    closed = true;
    older.client.setGate(&mayLeave);
    assert(!older.client.send(Msg()) && older.client.withheld());

    // a server that is only late lets in both, and the one that comes second is not used
    Link late(4, 1200);
    assert(server.opens == 2);
    ignoreOther(late, 1);

    Link nobody(-1);
    assert(nobody.client.state() == kDetached && server.opens == 2 && !nobody.client.send(Msg()));

    setenv("NBT_MOST_MINOR", "3", 1);
    Link chosen(4);
    assert(chosen.talks(0) && server.opens == 1 && server.asked[0] == 3);
    puts("link to a newer and an older MOST server passed");
    fflush(stdout);
    _exit(0);
}
