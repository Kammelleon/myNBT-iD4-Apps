// SPDX-License-Identifier: GPL-3.0-only
// HMI owns the page and the sidebar throughout the display session
#ifndef PLATFORM_SPORT_PAGE_PAGE_HPP
#define PLATFORM_SPORT_PAGE_PAGE_HPP
#include "platform/sport-page/poll.hpp"
#include "platform/sport-page/session.hpp"
#include "platform/sport-page/diagnostics.hpp"
#include "platform/come-back/come-back.hpp"
#include "platform/idrive/idrive_framework.hpp"
#include "platform/idrive/page_watch.hpp"
#include "platform/idrive/wakeup.hpp"
#include "platform/idrive/notice.hpp"

namespace sport_page {
class Page : public bmw::PluginApp {
public:
    Page(bmw::IDispatcher&, const char*, const bmw::Bundle&, const bmw::Bundle&, Screen&);
    void schedule();
    void close();

private:
    class Task : public bmw::Runnable {
    public:
        typedef void (Page::*Work)();
        Task(Page& page, Work work) : page_(page), work_(work) {}
        void run() { (page_.*work_)(); }
    private:
        Page& page_;
        Work work_;
    };
    // the feeds of the screen and, last, the car's unit settings
    enum { builtins = 4, capacity = builtins + max_feeds + 1 };
    struct Subscription {
        Page* page;
        unsigned index;
        Feed feed;
        Poll poll;
        uint64_t received_ms, heard_ms;
        unsigned heard;  // since the last summary
        bool logged, silent, quiet;
    };
    struct Press {
        Page* page;
        unsigned index;
    };
    struct UnitChoice {
        Page* page;
        units::Mode mode;
    };
    // the popup asked for, from 1, whether iDrive shows it and whether the page lost the focus to it
    struct PopupState {
        PopupState() : states(), open(0), shown(false), covered(false), focused(false), since(0) {}
        Press states[max_popups];
        unsigned open;
        bool shown, covered, focused;
        uint64_t since;  // the last change of the first two
    };
    static bool focus(void*, const bmw::Parcel&);
    static bool popupFocus(void*, const bmw::Parcel&);
    void configurePopups();
    bool covers(bool focused);
    void syncPopup();
    void focusPopup();
    static bool chooseUnits(void*, const bmw::Parcel&);
    static bool pressed(void*, const bmw::Parcel&);
    void configurePresses();
    bool runTask(uint64_t);
    bool endTask(uint64_t, const char* why, bool ran);
    void dropTask();
    void checkTask();
    void watchMotion(const char* text, uint64_t);
    static bool settingsFocus(void*, const bmw::Parcel&);
    void configureUnits();
    void receiveUnits(const char*);
    void showUnits(const char*);
    void tickUnits();
    static bool refresh(void*, const bmw::Parcel&);
    static bool receive(void*, const bmw::BasicString<unsigned short>&);
    void configure();
    void reportSilence();
    void subscribe();
    void requestCurrent();
    static void wake(void*, unsigned);
    static void proofDue(void*, unsigned);
    void leave();
    void finishDrawing();
    void startVisit(uint64_t);
    bool apply(const unsigned*, bool clearing = false);
    bool applyNative(bool clearing, bool accepted);
    bool applyParts(bool accepted);
    template<class Value> bool native(unsigned model, const Value& value, const char* name);
    bool next(bool ok, bool clearing, bool& accepted, bool& result);
    bool blank();
    void expireGet(unsigned, uint64_t);
    void reportGap(Subscription&, uint64_t);
    void reportQuiet(Subscription&, uint64_t);
    void reportReadings(unsigned);
    void reportFocus(bool enter, bool leave);
    void summarize();
    void prove();
    void tick() { dispatch(1); }
    void rescue() { dispatch(2); }
    void dispatch(unsigned);
    void fail(const char*);
    bool update(uint64_t);
    void writePermission();
    void requestReader(uint64_t, unsigned);
    Task proof_, tick_, rescue_;
    page_runtime::Wakeup wakeup_, proofClock_;
    page_runtime::Notice notice_;
    come_back::ComeBack come_back_;
    page_runtime::PageWatch watch_;
    const Install install_;
    pthread_mutex_t lock_, cds_lock_;
    Subscription routes_[capacity];
    unsigned routeCount_, unitRoute_;
    UnitChoice unitChoices_[units::modes];
    Press presses_[max_presses];
    PopupState popup_;
    units::Mode unitMode_;
    units::Car car_;
    units::Choice units_;
    Permission permission_;
    DidVisit didVisit_;
    Fallback fallback_;
    Sample samples_[5];
    bool focused_, shown_, pending_, closing_, started_, failed_, hasImage_, subscribed_, proofDone_, drawn_, trial_;
    bool imagePending_, visitPending_;
    Screen& screen_;
    const bool timing_;
    const unsigned readings_;
    unsigned images_[max_images];
    // what iDrive accepted last: a text, and a tick or a part as 0 unknown, 1 off or 2 on
    char texts_[max_texts][text_size];
    bool sent_[max_texts];
    unsigned char ticks_[max_ticks], parts_[max_parts], picture_;
    unsigned pressesSeen_;
    unsigned seen_, timer_, queued_, live_, blankTries_, guardTries_;
    unsigned faults_, readerStarts_, proofTries_, proofAsks_;
    unsigned visits_, valid_, changes_, asks_, timeouts_;
    uint64_t created_, entered_, firstQuery_, firstShown_, readerAsked_, focusedSince_;
    pid_t reader_;
    // the screen's program: waiting for the reader to finish, then running
    enum { no_task, handing_over, task_runs } taskPhase_;
    const char* const* taskArgs_;
    uint64_t taskSince_;
    pid_t task_;
};
}
#endif
