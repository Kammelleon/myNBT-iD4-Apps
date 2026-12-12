// SPDX-License-Identifier: GPL-3.0-only
// A single local dispatcher and a replaceable image model for the page lifecycle tests.
#ifndef APPS_BOOST_SPORT_PAGE_TEST_HMI_HOST_HPP
#define APPS_BOOST_SPORT_PAGE_TEST_HMI_HOST_HPP
#define APPS_BOOST_SPORT_PAGE_LAUNCH_HPP
#define APPS_BOOST_SPORT_PAGE_IMAGE_HPP
#define APPS_BOOST_SPORT_RAM_FILES_H
#define SPORT_HOME "."
#define SPORT_PROOF_MS 300
#define SPORT_DRAW_PROOF_MS 400
#define RAM3_SPORT_WANT "test-sport-want"
#define RAM3_SPORT_INPUT "test-sport-input"
#define RAM3_SPORT_FRAME "test-sport-frame"
#define RAM3_SPORT_DID "test-sport-did"
#define RAM3_SPORT_LOADED "test-sport-loaded"
#define RAM3_SPORT_PAGE_LOG "test-sport-page-log"
#include "apps/boost-sport/page/page.hpp"
#include "apps/boost-sport/page/clear_png.hpp"
#include <assert.h>
#include <atomic>

namespace bmw {
class IDispatcher {};
class Bundle {};
static FocusHandler focus, refresh;
static std::atomic<Runnable*> queue(0);
static CdsDelegate rpm;
static unsigned requests, subscriptions;

template<class T> BasicString<T>::BasicString(const T* text) : characters_(const_cast<T*>(text)) {}
template<class T> BasicString<T>::~BasicString() {}
Parcel::Parcel() : storage_() {}
Parcel::Parcel(bool value) : storage_() { storage_[0] = value; }
bool Parcel::readBool(bool& state) const { state = storage_[0] != 0; return true; }
PluginApp::PluginApp(IDispatcher&, BasicString<char>, const Bundle&, const Bundle&) {}
PluginApp::~PluginApp() {}
bool PluginApp::start() { return true; }
void PluginApp::stop() {}
void PluginApp::addHandler(unsigned, unsigned, const FocusHandler& handler) { focus = handler; }
void PluginApp::post(Runnable* task, unsigned delay_ms) {
    // A wall clock jump would strand any delayed refresh in the BMW queue.
    if (!delay_ms) assert(!queue.exchange(task));
}
// the real framework drops a reply whose property was never subscribed
void PluginApp::cdsGetPropertyAsync(BasicString<char>& name, const CdsDelegate&) {
    assert(subscriptions == 4);
    if (!strcmp(name.data(), "engine.RPMSpeed")) ++requests;
}
void PluginApp::cdsAddPropertyChangedEventHandler(BasicString<char>& name, unsigned, const CdsDelegate& delegate) {
    if (!strcmp(name.data(), "engine.RPMSpeed")) rpm = delegate;
    ++subscriptions;
}
static void setFocus(bool active) {
    assert(focus.function(focus.object, Parcel(active)));
}
static void dispatch() {
    for (unsigned i = 0; i < 200 && !queue.load(); ++i) usleep(10000);
    Runnable* task = queue.exchange(0);
    assert(task);
    task->run();
}
}

namespace sport_page {
static bool visible, blur, broken;
static unsigned frames, clears, rejected, checksum;
static void (*clearing)();
static unsigned panels, readers, gone, counted;
// the page ties its proofs to the library file it was loaded from
static void library(const char* contents) {
    unlink("libBoostSport.so");
    const int fd = open("libBoostSport.so", O_WRONLY | O_CREAT | O_EXCL, 0644);
    assert(fd >= 0 && write(fd, contents, strlen(contents)) == ssize_t(strlen(contents)) && !close(fd));
}
static pid_t launch(bool panel) {
    ++(panel ? panels : readers);
    return panel ? 7 : 9;
}
static bool alive(pid_t pid) {
    if (pid == 7 && gone) return --gone, false;
    return pid == 7;
}
void registerAction(bmw::PluginApp*, unsigned, const bmw::FocusHandler& flag) { bmw::refresh = flag; }
static bool show(bmw::PluginApp*, const unsigned char* png, unsigned bytes, unsigned& calls) {
    ++calls;
    if (png == clear_png) {
        assert(bytes == sizeof clear_png);
        ++clears;
        if (clearing) clearing();
        if (clears <= rejected) return false;
        visible = false;
        return true;
    }
    ++frames;
    visible = true;
    if (blur) bmw::setFocus(false);
    return true;
}
static int receiveImage(Response& h, unsigned char*, unsigned, unsigned last, uint64_t now) {
    counted = last;
    h.sequence = last + 1;
    h.stamp = now;
    h.bytes = 64;
    h.checksum = checksum;
    return broken ? -1 : 2;
}
}
#endif
