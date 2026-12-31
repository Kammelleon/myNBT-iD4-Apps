// SPDX-License-Identifier: GPL-3.0-only
// what the pages tell iDrive to do and what they read of the car, over a pretended framework
#define COME_BACK_OPTION "come-back-test"
#include "platform/idrive/idrive_framework.hpp"

namespace bmw {
template<> BasicString<char>::BasicString(const char* text) : characters_(const_cast<char*>(text)) {}
template<> BasicString<char>::~BasicString() {}
template<> BasicString<unsigned short>::BasicString(const unsigned short* text)
    : characters_(const_cast<unsigned short*>(text)) {}
template<> BasicString<unsigned short>::~BasicString() {}
}

#include "platform/come-back/come-back.hpp"
#include <assert.h>
#include <stdio.h>
#include <vector>

struct Added {
    unsigned component, event;
    bmw::FocusHandler handler;
};
static std::vector<Added> added;
static std::vector<unsigned> triggered;
static std::vector<unsigned> actions;
static std::vector<bmw::CdsDelegate> watched;
static bool said;

namespace bmw {
Parcel::Parcel(bool value) { storage_[0] = value; }
bool Parcel::readBool(bool& value) const {
    value = storage_[0] != 0;
    return true;
}
PluginApp::PluginApp(IDispatcher&, BasicString<char>, const Bundle&, const Bundle&) {}
PluginApp::~PluginApp() {}
void PluginApp::addHandler(unsigned component, unsigned event, const FocusHandler& handler) {
    const Added one = {component, event, handler};
    added.push_back(one);
}
void PluginApp::addHandler(unsigned action, const FocusHandler&) { actions.push_back(action); }
void PluginApp::triggerEvent(unsigned event) { triggered.push_back(event); }
void PluginApp::post(Runnable* work, unsigned) { work->run(); }
void PluginApp::cdsAddPropertyChangedEventHandler(BasicString<char>&, unsigned, const CdsDelegate& handler) {
    watched.push_back(handler);
}
}

static void say(const char*) { said = true; }

static void tell(unsigned component, unsigned event, bool value) {
    for (unsigned i = 0; i < added.size(); ++i)
        if (added[i].component == component && added[i].event == event)
            added[i].handler.function(added[i].handler.object, bmw::Parcel(value));
}

static void car(unsigned signal, const char* text) {
    unsigned short wide[64] = {};
    for (unsigned i = 0; text[i]; ++i) wide[i] = text[i];
    const bmw::BasicString<unsigned short> message(wide);
    watched[signal].function(watched[signal].object, message);
}

static void signals() {
    const struct { const char* text; bool good; int value; } cases[] = {
        {"{\"gear\":2}", true, 2}, {"{ \"gear\" : 5 }", true, 5}, {"{\"gear\":-1}", false, 0},
        {"{\"gears\":2}", false, 0},
        {"{\"gear\":null}", false, 0}, {"{\"gear\":256}", false, 0}, {"", false, 0}
    };
    for (unsigned i = 0; i < sizeof cases / sizeof *cases; ++i) {
        unsigned short wide[64] = {};
        for (unsigned k = 0; cases[i].text[k]; ++k) wide[k] = cases[i].text[k];
        int value = 0;
        assert(come_back::read_signal(wide, "gear", value) == cases[i].good && value == cases[i].value);
    }
    int value = 0;
    assert(!come_back::read_signal(0, "gear", value));
}

int main() {
    signals();
    static int nothing;
    bmw::PluginApp page(*reinterpret_cast<bmw::IDispatcher*>(&nothing), bmw::BasicString<char>("Test"),
                        *reinterpret_cast<bmw::Bundle*>(&nothing), *reinterpret_cast<bmw::Bundle*>(&nothing));
    // without the option nothing is asked and nothing happens
    remove(come_back::option);
    come_back::ComeBack off(page, 10, say);
    off.listen(true);
    off.subscribe();
    off.focus(true);
    off.focus(false);
    assert(added.empty() && watched.empty() && triggered.empty() && !said);
    off.close();

    FILE* file = fopen(come_back::option, "w");
    assert(file && fclose(file) == 0);
    come_back::ComeBack fresh(page, 10, say);
    fresh.listen(false);
    assert(added.size() == 1 && added[0].component == 10);
    fresh.close();
    added.clear();
    come_back::ComeBack on(page, 10, say);
    on.listen(true);
    on.subscribe();
    on.subscribe();
    assert(added.size() == 2 && watched.size() == 2 && actions.back() == 7702);
    tell(0, 12, true);
    assert(triggered.size() == 1 && triggered[0] == 7700 && said);

    // into reverse and out again, with the page beside the menu afterwards
    tell(10, 11, true);
    on.focus(true);
    on.focus(false);
    car(0, "{\"gear\":2}");
    car(1, "{\"PDCStatus\":1}");
    usleep(1200000);
    assert(triggered.size() == 1);
    car(1, "{\"PDCStatus\":2}");
    car(0, "{\"gear\":5}");
    usleep(500000);
    assert(triggered.size() == 1);
    usleep(900000);
    assert(triggered.size() == 2 && triggered[1] == 7700);
    on.close();
    remove(come_back::option);
    puts("Return of a page passed");
}
