// SPDX-License-Identifier: GPL-3.0-only
// boost and torque page: iDrive lifecycle and page state
#ifndef APPS_BOOST_AND_TORQUE_PAGE_PAGE_HPP
#define APPS_BOOST_AND_TORQUE_PAGE_PAGE_HPP

#include "apps/boost-and-torque/page/reader_start_policy.hpp"
#include "apps/boost-and-torque/page/shown_dials.hpp"
#include "platform/idrive/idrive_framework.hpp"
#include "apps/boost-and-torque/page/torque_sample.hpp"
#include "apps/boost-and-torque/page/display_guard.hpp"
#include "platform/idrive/page_watch.hpp"
#include "platform/idrive/wakeup.hpp"
#include "platform/idrive/notice.hpp"
#include "platform/sport-page/units.hpp"
#ifdef DESIGN_BARS
#include "apps/boost-and-torque/bars/bars.hpp"
#endif
#include <pthread.h>

namespace boost_and_torque {
class Page : public bmw::PluginApp {
    class Tick : public bmw::Runnable {
    public:
        explicit Tick(Page& owner) : owner_(owner) {}
        void run() { owner_.sample(); }
    private:
        Page& owner_;
    };
    class Proof : public bmw::Runnable {
    public:
        explicit Proof(Page& owner) : owner_(owner) {}
        void run() { owner_.proveWhenDue(); }
    private:
        Page& owner_;
    };
    class TorqueSubscription : public bmw::Runnable {
    public:
        explicit TorqueSubscription(Page& owner) : owner_(owner) {}
        void run() { owner_.subscribeTorque(); }
    private:
        Page& owner_;
    };
    struct UnitChoice {
        Page* page;
        units::Mode mode;
    };
    struct Counts {
        unsigned images, texts, failed, unconfirmed;
        void record(const page_values::Changes& changed, const page_values::Changes& delivered);
    };
public:
    Page(bmw::IDispatcher& dispatcher, const char* name, const bmw::Bundle& params, const bmw::Bundle& cfg);
    void startTimers();
    void close();

private:
    static void wakeTick(void* context, unsigned token);
    static void wakeProof(void* context, unsigned token);
    void postProof();
    void proveWhenDue();
    void subscribeTorque();
    void unsubscribeTorque();
    void askTorque(uint64_t now_ms);
    static bool onTorque(void* object, const bmw::BasicString<unsigned short>& value);
    static bool focus(void* object, const bmw::Parcel& parcel);
    static bool onUnits(void* object, const bmw::BasicString<unsigned short>& value);
    static bool settingsFocus(void* object, const bmw::Parcel& parcel);
    static bool chooseUnits(void* object, const bmw::Parcel& parcel);
    void configureUnits();
    void showUnits(const char* why);
    void subscribeUnits();
    void askUnits(uint64_t now_ms);
    void unsubscribeUnits();
    void tickUnits();
    void updateLabels(const units::Choice& choice);
    void setVisible(bool visible);
    template<class Value> bool update(unsigned model, const Value& value);
    void sample();
    page_values::Changes updateDials(const page_values::Display& display, const page_values::Changes& changed);
    void recordDials(const page_values::Display& display, const page_values::Changes& changed,
                     const page_values::Changes& delivered);
    void postTick(uint64_t woke);
    void reportReadings(const page_values::Display& display);
    bool begin(uint64_t run);
    void rearm(unsigned period_ms, unsigned token);
    void summarize();

#ifdef DESIGN_BARS
    bars::Row painted_[page_values::dial_count];
    bool paint(unsigned row, const bars::Row& wanted, unsigned from, unsigned end);
#endif
    Tick tick_;
    Proof proof_;
    TorqueSubscription torque_subscription_;
    page_runtime::Wakeup timer_, proof_timer_;
    page_runtime::Notice notice_;
    page_runtime::PageWatch watch_;
    page_runtime::DisplayGuard drawing_;
    unsigned generation_;
    uint64_t created_ms_;
    pthread_mutex_t lock_, want_lock_;
    pthread_mutex_t subscription_lock_;
    bool visible_, pending_, closing_, refresh_;
    bool torque_subscribed_;
    unsigned torque_rejected_;
    uint64_t torque_asked_ms_, units_asked_ms_;
    page_torque::Sample torque_sample_;
    unsigned period_ms_;
    uint64_t shown_at_ms_;
    unsigned torque_events_, readings_;
    Counts counts_;
    page_values::Shown shown_;
    page_values::Retries retries_;
    page_values::ReaderStart reader_;
    UnitChoice unit_choices_[units::modes];
    units::Mode unit_mode_;
    units::Car car_;
    units::Choice units_, labels_;
    bool labeled_;
};
}
#endif
