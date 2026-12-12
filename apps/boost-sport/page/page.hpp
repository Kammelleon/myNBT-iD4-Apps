// SPDX-License-Identifier: GPL-3.0-only
// HMI owns the page and the sidebar throughout the display session
#ifndef APPS_BOOST_SPORT_PAGE_PAGE_HPP
#define APPS_BOOST_SPORT_PAGE_PAGE_HPP
#include "apps/boost-sport/page/poll.hpp"
#include "apps/boost-sport/page/session.hpp"
#include "platform/idrive/idrive_framework.hpp"
#include "platform/idrive/wakeup.hpp"

namespace sport_page {
class Page : public bmw::PluginApp {
public:
    Page(bmw::IDispatcher&, const char*, const bmw::Bundle&, const bmw::Bundle&);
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
    struct Subscription {
        Page* page;
        Field index;
    };
    static bool focus(void*, const bmw::Parcel&);
    static bool refresh(void*, const bmw::Parcel&);
    static bool receive(void*, const bmw::BasicString<unsigned short>&);
    void subscribe();
    void requestCurrent();
    static void wake(void*, unsigned);
    static void proofDue(void*, unsigned);
    void leave();
    void finishDrawing();
    void startVisit(uint64_t);
    bool presentImage(const unsigned char*, unsigned);
    bool blank();
    bool frame(const Response&, uint64_t&);
    bool stopForBudget();
    void expireGet(unsigned, uint64_t);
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
    const Install install_;
    pthread_mutex_t lock_, cds_lock_;
    Subscription routes_[4];
    Poll polls_[4];
    Permission permission_;
    Sample samples_[5];
    bool focused_, shown_, pending_, closing_, started_, failed_, hasImage_, subscribed_, proofDone_, drawn_, trial_;
    bool imagePending_, visitPending_, budgetNoted_;
    unsigned generation_, sequence_, seen_, timer_, queued_, live_, blankTries_;
    unsigned frameBytes_, frameChecksum_;
    unsigned faults_, panelStarts_, readerStarts_, refused_, proofTries_, proofAsks_;
    uint64_t created_, entered_, lastFrame_, firstQuery_, firstShown_, readerAsked_;
    pid_t panel_, reader_;
    unsigned char png_[max_bytes];
};
}
#endif
