// SPDX-License-Identifier: GPL-3.0-only
// drive the page with a fake dispatcher and a replaceable painter
#define TEMPERATURES_HOST_TEST
#define RAM3_TEMPERATURES_INPUT "temperature-input"
#define RAM3_TEMPERATURES_FRAME "temperature-frame"
#define RAM3_TEMPERATURES_PAINTER_LOG "temperature-panel-log"
#include "apps/engine-temperatures/page/page.hpp"
#include "platform/idrive/clear_png.hpp"
#include "platform/idrive/image.hpp"
#include <assert.h>

namespace {
bmw::FocusHandler focus;
bmw::Runnable* tick;
unsigned launches, stops, frames, clears;
bool alive, blur;
const unsigned char* picture;
}
namespace bmw {
class IDispatcher {};
class Bundle {};

template<class T> BasicString<T>::BasicString(const T* text) : characters_(const_cast<T*>(text)) {}
template<class T> BasicString<T>::~BasicString() {}
Parcel::Parcel(bool value) : storage_() { storage_[0] = value; }
bool Parcel::readBool(bool& state) const { state = storage_[0] != 0; return true; }
PluginApp::PluginApp(IDispatcher&, BasicString<char>, const Bundle&, const Bundle&) {}
PluginApp::~PluginApp() {}
bool PluginApp::start() { return true; }
void PluginApp::stop() {}
void PluginApp::addHandler(unsigned, unsigned, const FocusHandler& handler) { focus = handler; }
void PluginApp::post(Runnable* task, unsigned delay_ms) {
    if (delay_ms <= 150) {
        assert(!tick);
        tick = task;
    }
}
void PluginApp::cdsAddPropertyChangedEventHandler(BasicString<char>&, unsigned, const CdsDelegate&) {}
void PluginApp::cdsRemovePropertyChangedEventHandler(BasicString<char>&) {}
void PluginApp::cdsGetPropertyAsync(BasicString<char>&, const CdsDelegate&) {}

Image::Image(const unsigned char* png, unsigned count) : filename_(""), stream_(), loaded_(true) {
    const unsigned words[6] = {0, 0, count, 0, 0, 0};
    memcpy(static_cast<void*>(&stream_), words, sizeof words);
    picture = png;
}
const BufferStream& Image::getImageStream() const { return stream_; }
BufferStream::~BufferStream() {}
const void* BufferStream::getBuffer() const { return picture; }
}
static void setFocus(bool active) {
    assert(focus.function(focus.object, bmw::Parcel(active)));
}

bool sport_page::installImage(bmw::PluginApp*, unsigned model, const bmw::Image&) {
    assert(model == 31);
    if (picture == clear_png) ++clears;
    else {
        ++frames;
        if (blur) setFocus(false);
    }
    return true;
}
namespace temperatures {
static pid_t launchPainter(unsigned visit) {
    assert(visit);
    ++launches;
    alive = true;
    return 17;
}

static bool painterAlive(pid_t pid) { return pid == 17 && alive; }

static void stopPainter(pid_t pid) {
    if (painterAlive(pid)) ++stops;
    alive = false;
}
}

#include "apps/engine-temperatures/page/display.cpp"
#include "apps/engine-temperatures/page/page.cpp"
#include "apps/engine-temperatures/page/temperature_subscription.cpp"
static void dispatch() {
    bmw::Runnable* task = tick;
    assert(task);
    tick = 0;
    task->run();
}

static void frame(unsigned visit, unsigned sequence, const char* file) {
    static unsigned char png[max_bytes];
    FILE* in = fopen(file, "rb");
    assert(in);
    const unsigned count = fread(png, 1, sizeof png, in);
    assert(count > 57 && !fclose(in));
    const Response h = {page_runtime::now_ms(), unsigned(getpid()), visit, sequence, count, digest(png, count)};
    assert(publish(RAM3_TEMPERATURES_FRAME, RAM3_TEMPERATURES_FRAME ".new", &h, sizeof h, png, count));
}

int main() {
    bmw::IDispatcher dispatcher;
    bmw::Bundle config;
    temperatures::Page page(dispatcher, "EngineTemperatures", config, config);
    const char* const cold = "out/engine-temperatures-cold.png";
    setFocus(true);
    dispatch();
    assert(launches == 1 && clears == 1 && !frames);
    frame(9, 1, cold);
    dispatch();
    assert(!frames);
    frame(1, 1, cold);
    dispatch();
    frame(1, 2, cold);
    dispatch();
    assert(frames == 1);
    alive = false;
    dispatch();
    assert(launches == 2);
    frame(1, 1, cold);
    dispatch();
    assert(frames == 1);
    alive = false;
    dispatch();
    assert(!tick && clears == 2 && launches == 2);

    setFocus(false);
    setFocus(true);
    dispatch();
    assert(clears == 3 && launches == 3);
    blur = true;
    frame(2, 1, "out/engine-temperatures-hot.png");
    dispatch();
    assert(frames == 2 && stops == 1 && !tick);
    assert(access(RAM3_TEMPERATURES_INPUT, F_OK) != 0 && access(RAM3_TEMPERATURES_FRAME, F_OK) != 0);
    blur = false;
    setFocus(true);
    dispatch();
    assert(clears == 4 && launches == 4);
    temperatures::image_calls = idrive_picture::final_clear - 1;
    frame(3, 1, cold);
    dispatch();
    assert(clears == 5 && frames == 3 && !tick);
    assert(temperatures::image_calls == idrive_picture::image_budget);
    setFocus(false);
    setFocus(true);
    dispatch();
    assert(clears == 5 && launches == 4 && !tick);
    page.close();
}
