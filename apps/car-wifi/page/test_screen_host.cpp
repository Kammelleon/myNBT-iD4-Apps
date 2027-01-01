// SPDX-License-Identifier: GPL-3.0-only
// the rows and the QR code with the Wi-Fi on, off, never made, renewed while the page is open, and with odd records
#include "apps/car-wifi/page/screen.hpp"
#include <assert.h>
#include <stdio.h>

using namespace car_wifi;
const Paths car_wifi::paths = {"running.test", "kept.test", "port.test"};

// iDrive's side: it copies the picture of the code, or refuses it
static unsigned sent, bytes;
static bool refuse;
static unsigned char last[40960];
namespace bmw {
template<class T> BasicString<T>::BasicString(const T* text) : characters_(const_cast<T*>(text)) {}
template<class T> BasicString<T>::~BasicString() {}
BufferStream::~BufferStream() {}
const void* BufferStream::getBuffer() const { return last; }
Image::Image(const unsigned char* png, unsigned size) : filename_(""), stream_(), loaded_(true) {
    memcpy(last, png, bytes = size);
}
const BufferStream& Image::getImageStream() const { return stream_; }
}
bool drawn_picture::install(bmw::PluginApp*, unsigned model, const bmw::Image&) {
    assert(model == 32);
    ++sent;
    return !refuse;
}
static bmw::PluginApp& page = *reinterpret_cast<bmw::PluginApp*>(last);

static void write(const char* path, const char* text) {
    FILE* file = fopen(path, "w");
    assert(file && fputs(text, file) >= 0 && !fclose(file));
}
static void forget() {
    unlink(paths.running);
    unlink(paths.kept);
    unlink(paths.port);
}
static void is(const WifiScreen& s, const char* name, const char* password, const char* address, const char* state) {
    const char* const wanted[] = {name, password, address, state};
    for (unsigned i = 0; i < 4; ++i) assert(!strcmp(s.text(4 + i), wanted[i]));
}
static const char* const at = "192.168.105.1:8000";
static const char* const record = "ssid BMW 12345\npassphrase abcd2345efgh6789\nchannel 36\nbssid 02:00:00:00:00:01\n";

static void pictures() {
    forget();
    WifiScreen screen;
    write(paths.kept, record);
    screen.enter();
    screen.expire(1000);
    assert(!screen.picture() && !screen.part(0));

    // hidden until iDrive took it, and again when the Wi-Fi is off
    write(paths.running, record);
    screen.expire(3000);
    assert(screen.picture() == 1 && !screen.part(0));
    screen.showPicture(page);
    assert(screen.part(0) && sent == 1 && bytes > 1000 && !memcmp(last, "\x89PNG", 4));
    unlink(paths.running);
    screen.expire(5000);
    assert(!screen.part(0));

    // the same network needs no new picture on the next visit, another one does, and a refused one stays hidden
    write(paths.running, record);
    screen.enter();
    assert(!screen.part(0));
    screen.expire(5100);
    assert(screen.part(0) && screen.picture() == 1);
    write(paths.running, "ssid a;b\npassphrase c\\d:e\"f,g\n");
    screen.expire(7100);
    refuse = true;
    screen.showPicture(page);
    assert(screen.picture() == 2 && !screen.part(0));
    Network odd;
    char code[Network::code_size];
    assert(odd.read(paths.running));
    odd.code(code);
    assert(!strcmp(code, "WIFI:T:WPA;S:a\\;b;P:c\\\\d\\:e\\\"f\\,g;;"));
}

int main() {
    pictures();
    forget();
    WifiScreen screen;
    screen.expire(1000);
    is(screen, "-", "-", "-", "Not set up");

    write(paths.kept, record);
    screen.expire(2900);
    is(screen, "-", "-", "-", "Not set up");
    screen.expire(3000);
    is(screen, "BMW 12345", "abcd2345efgh6789", at, "Off");

    write(paths.running, "ssid New name\npassphrase other2345\n");
    screen.expire(5000);
    is(screen, "New name", "other2345", at, "On, port 8000 is off");
    write(paths.port, "");
    screen.expire(7000);
    is(screen, "New name", "other2345", at, "On");

    screen.enter();
    is(screen, "-", "-", "-", "Not set up");

    // a damaged running record gives way to the kept one, and a key counts only at the start of a line
    write(paths.running, "ssid passphrase x\nchannel 36\n");
    screen.expire(7100);
    is(screen, "BMW 12345", "abcd2345efgh6789", at, "Off");

    write(paths.running, "passphrase 1234567890123456789012345\r\nssid A\r\n");
    screen.enter();
    screen.expire(9100);
    is(screen, "A", "Too long, see Apps Manager", at, "On");

    // more than a password or a record can hold
    char huge[700];
    memset(huge, 'x', sizeof huge - 1);
    huge[sizeof huge - 1] = 0;
    memcpy(huge, "ssid A\npassphrase ", 18);
    write(paths.running, huge);
    unlink(paths.kept);
    screen.enter();
    screen.expire(12000);
    is(screen, "-", "-", "-", "Not set up");

    unsigned ids[1];
    screen.blank(ids);
    assert(screen.count() == 1 && ids[0] == 55000 && screen.texts() == 8 && !screen.readings());
    forget();
    puts("Car Wi-Fi: every state, renewal and odd records");
}
