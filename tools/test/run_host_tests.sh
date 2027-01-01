#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build and run every app's host tests with the system g++ (Linux, or the qnx-open-host container).
# usage: tools/test/run_host_tests.sh   (from anywhere in the repository)
set -eu
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
cd "$WORK"
mkdir -p out
F="-Wall -Wextra -Werror -I$ROOT"
P="$ROOT/apps/boost-and-torque"

run() { echo "== $1"; "./$1"; }

for t in test_dial_values_host test_shown_dials_host test_startup_guard_host test_torque_host; do
    g++ -std=c++03 $F -pthread "$P/page/$t.cpp" -o "$t"
    run "$t"
done
for style in basic gauges bars; do
    g++ -std=c++03 $F "$P/$style/test_${style}_host.cpp" -o "boost_$style"
    run "boost_$style"
    flag=$(echo "$style" | tr 'a-z' 'A-Z')
    g++ -std=c++03 $F "-DSTYLE_$flag" "$P/page/test_units_host.cpp" -o boost_units
    run boost_units
done
g++ -std=c++03 $F -DSTYLE_BARS "$P/page/test_bar_records_host.cpp" -o boost_bar_records
run boost_bar_records
for t in test_pending_request_host test_read_schedule_host test_engine_profile_host; do
    g++ -std=c++11 $F "$P/reader/$t.cpp" -o "$t"
    run "$t"
done
g++ -std=c++11 $F -I"$ROOT/platform/most-dsi" -pthread -Wl,--wrap=clock_gettime "$P/reader/test_most_transport_host.cpp" \
    "$P/reader/most_transport.cpp" "$P/reader/most_transport_events.cpp" -o test_most_transport_host
run test_most_transport_host
g++ -std=c++11 $F -I"$ROOT/platform/most-dsi" -pthread "$P/reader/test_list_host.cpp" \
    "$P/reader/most_transport.cpp" "$P/reader/most_transport_events.cpp" -o test_boost_list_host
run test_boost_list_host
gcc -std=gnu99 $F "$ROOT/platform/session-log/test_log_host.c" "$ROOT/platform/session-log/lines.c" -o test_log_host
run test_log_host
g++ -std=c++03 $F -pthread "$ROOT/platform/idrive/test_page_watch_host.cpp" -o test_page_watch_host -lrt
run test_page_watch_host
for t in test_rule_host test_retry_host test_come_back_host; do
    g++ -std=c++03 $F -pthread "$ROOT/platform/come-back/$t.cpp" -o "$t" -lrt
    run "$t"
done
for t in test_find_helper_host test_record_host; do
    g++ -std=c++03 $F "$ROOT/platform/while-driving/$t.cpp" -o "$t"
    run "$t"
done
g++ -std=c++03 $F "$ROOT/platform/idrive/test_words_host.cpp" -o test_words_host
run test_words_host
g++ -std=c++03 $F -pthread "$ROOT/platform/idrive/test_notice_host.cpp" -o test_notice_host
run test_notice_host
SPORT="$ROOT/apps/boost-sport"
for t in test_reader_host test_masks_host test_refusals_host; do
    g++ -std=c++11 $F -I"$ROOT/platform/most-dsi" "$ROOT/platform/sport-reader/$t.cpp" \
        "$ROOT/platform/sport-reader/test_table_host.cpp" -o "$t"
    run "$t"
done
for t in test_channels_host test_silent_unit_host test_places_host; do
    g++ -std=c++11 $F -I"$ROOT/platform/most-dsi" "$ROOT/platform/sport-reader/$t.cpp" -o "$t"
    run "$t"
done
for t in test_list_host test_list_losses_host; do
    g++ -std=c++11 $F "$ROOT/platform/sport-reader/$t.cpp" -o "$t"
    run "$t"
done
g++ -std=c++11 $F -I"$ROOT/platform/most-dsi" -pthread "$ROOT/platform/sport-reader/test_list_transport_host.cpp" \
    "$ROOT/platform/sport-reader/transport.cpp" -o test_list_transport_host
run test_list_transport_host
g++ -std=c++11 $F -I"$ROOT/platform/most-dsi" -pthread "$ROOT/platform/sport-reader/test_link_host.cpp" \
    "$ROOT/platform/most-dsi/most/client.cpp" -o test_link_host
run test_link_host
for t in test_dids_host test_values_host test_poll_host test_value_host test_feeds_host test_mixed_host \
         test_units_host test_native_host test_task_host test_popup_host test_oil_sensor_host \
         test_task_feed_host test_gearbox_host; do
    channels=4
    case "$t" in
        test_dids_host) channels=16 ;;
        test_mixed_host) channels=5 ;;
    esac
    g++ -std=c++11 $F -pthread -DSPORT_PAGE_CHANNELS=$channels "$ROOT/platform/sport-page/$t.cpp" -o "$t"
    run "$t"
done
for t in page/test_scales_host page/test_lifecycle_host page/test_faults_host \
         page/test_session_host; do
    g++ -std=c++11 $F -pthread -I"$ROOT/platform/most-dsi" "$SPORT/$t.cpp" -o sport_test
    echo "$t"
    run sport_test
done
for t in basic/test_basic_host gauges/test_gauges_host bars/test_bars_host classic/test_classic_host; do
    g++ -std=c++11 $F "$SPORT/$t.cpp" -o sport_look
    run sport_look
done
DIDS=-DSPORT_PAGE_CHANNELS=sport::channelCount
g++ -std=c++11 $F -pthread $DIDS "$SPORT/page/test_oil_host.cpp" "$SPORT/reader/files.cpp" -o sport_oil
run sport_oil
TIMER="$ROOT/apps/acceleration-timer"
gcc -std=c99 $F -c "$TIMER/acceleration/acceleration.c" "$TIMER/acceleration/view.c" "$TIMER/acceleration/finish.c"
gcc -std=c99 $F "$TIMER/acceleration/test_logic.c" acceleration.o view.o finish.o -o test_acceleration
run test_acceleration </dev/null
gcc -std=c99 $F "$TIMER/acceleration/test_imperial.c" acceleration.o view.o finish.o -o test_imperial
run test_imperial
for t in page/test_page_host basic/test_basic_host gauges/test_gauges_host bars/test_bars_host \
         classic/test_classic_host; do
    g++ -std=c++11 $F -pthread "$TIMER/$t.cpp" acceleration.o view.o finish.o -o timer_test
    echo "$t"
    run timer_test
done
for style in BASIC GAUGES BARS CLASSIC; do
    g++ -std=c++11 $F -pthread -DSTYLE_$style "$TIMER/page/test_units_host.cpp" \
        acceleration.o view.o finish.o -o timer_units
    run timer_units
done
TRIP="$ROOT/apps/trip-and-fuel"
for t in page/test_trip_host page/test_distance_host page/test_window_host \
         basic/test_basic_host gauges/test_gauges_host bars/test_bars_host classic/test_classic_host; do
    g++ -std=c++11 $F -pthread "$TRIP/$t.cpp" -o trip_test
    echo "$t"
    run trip_test
done
for style in BASIC GAUGES BARS CLASSIC; do
    g++ -std=c++03 $F -DSTYLE_$style "$TRIP/page/test_tank_host.cpp" -o trip_tank
    run trip_tank
done
COST="$ROOT/apps/trip-cost"
for t in test_price_host test_fullest_host test_costs_host test_distance_host test_screen_host; do
    g++ -std=c++11 $F -pthread "$COST/page/$t.cpp" -o "cost_$t"
    run "cost_$t"
done
for t in page/test_force_host basic/test_basic_host gauges/test_gauges_host classic/test_classic_host; do
    g++ -std=c++11 $F -pthread "$ROOT/apps/g-force/$t.cpp" -o force_test
    echo "$t"
    run force_test
done
HEALTH="$ROOT/apps/tuning-health"
gcc -std=c99 $F -c "$HEALTH/health/health.c" "$HEALTH/health/reading.c"
gcc -std=c99 $F "$HEALTH/health/test_logic.c" health.o reading.o -o test_health
run test_health
g++ -std=c++11 $F -pthread $DIDS "$HEALTH/page/test_health_host.cpp" "$HEALTH/reader/files.cpp" \
    health.o reading.o -o health_test
run health_test
for style in basic gauges bars classic; do
    flag=$(echo "$style" | tr 'a-z' 'A-Z')
    g++ -std=c++11 $F -DSTYLE_$flag "$HEALTH/$style/test_${style}_host.cpp" health.o reading.o -o health_style
    run health_style
done
g++ -std=c++11 $F -pthread $DIDS "$HEALTH/page/test_channels_host.cpp" "$HEALTH/reader/files.cpp" \
    health.o reading.o -o health_channels
run health_channels
g++ -std=c++11 $F -pthread $DIDS "$HEALTH/page/test_oil_host.cpp" "$HEALTH/reader/files.cpp" \
    health.o reading.o -o health_oil
run health_oil
TEMPS="$ROOT/apps/engine-temperatures"
g++ -std=c++11 $F -pthread $DIDS "$TEMPS/page/test_temperatures_host.cpp" "$TEMPS/reader/files.cpp" -o test_temperatures
run test_temperatures
for style in basic gauges bars classic; do
    flag=$(echo "$style" | tr 'a-z' 'A-Z')
    for t in test_${style}_host test_manual_host; do
        g++ -std=c++11 $F -DSTYLE_$flag "$TEMPS/$style/$t.cpp" -o temps_style
        run temps_style
    done
done
g++ -std=c++11 $F -pthread $DIDS "$TEMPS/page/test_fahrenheit_host.cpp" "$TEMPS/reader/files.cpp" -o test_fahrenheit
run test_fahrenheit
g++ -std=c++11 $F -pthread $DIDS "$TEMPS/page/test_channels_host.cpp" "$TEMPS/reader/files.cpp" -o temps_channels
run temps_channels
g++ -std=c++11 $F -pthread $DIDS "$TEMPS/page/test_oil_host.cpp" "$TEMPS/reader/files.cpp" -o temps_oil
run temps_oil
g++ -std=c++11 $F -pthread $DIDS "$TEMPS/page/test_manual_host.cpp" "$TEMPS/reader/files.cpp" -o temps_manual
run temps_manual
g++ -std=c++11 $F -pthread $DIDS "$TEMPS/page/test_fan_host.cpp" "$TEMPS/reader/files.cpp" -o temps_fan
run temps_fan
g++ -std=c++11 $F -pthread "$TEMPS/page/test_replies_host.cpp" -o test_replies
run test_replies
FILTER="$ROOT/apps/particulate-filter"
for t in test_regeneration_host test_watching_host test_readings_host; do
    g++ -std=c++03 $F "$FILTER/filter/$t.cpp" -o "$t"
    run "$t"
done
g++ -std=c++11 $F -pthread $DIDS -DSPORT_PAGE_RAW_LIMIT=0xFFFFFFFFu "$FILTER/page/test_filter_page_host.cpp" \
    "$FILTER/reader/files.cpp" -o test_filter_page
run test_filter_page
for style in basic gauges bars classic; do
    flag=$(echo "$style" | tr 'a-z' 'A-Z')
    g++ -std=c++11 $F -DSTYLE_$flag "$FILTER/$style/test_${style}_host.cpp" -o filter_style
    run filter_style
done
BATTERY="$ROOT/apps/battery"
g++ -std=c++03 $F "$BATTERY/battery/test_readings_host.cpp" -o test_battery_readings
run test_battery_readings
g++ -std=c++11 $F -pthread $DIDS "$BATTERY/page/test_battery_page_host.cpp" "$BATTERY/reader/files.cpp" -o test_battery_page
run test_battery_page
for style in basic gauges bars classic; do
    flag=$(echo "$style" | tr 'a-z' 'A-Z')
    g++ -std=c++11 $F -DSTYLE_$flag "$BATTERY/$style/test_${style}_host.cpp" -o battery_style
    run battery_style
done
OIL="$ROOT/apps/oil-pressure"
for t in oil/test_readings_host classic/test_classic_host gauges/test_gauges_host bars/test_bars_host; do
    g++ -std=c++03 $F "$OIL/$t.cpp" -o oil_test
    run oil_test
done
g++ -std=c++11 $F -pthread $DIDS -DSTYLE_CLASSIC "$OIL/page/test_pressure_page_host.cpp" "$OIL/reader/files.cpp" -o test_pressure_page
run test_pressure_page
SOVIETICO="$ROOT/apps/modo-sovietico"
gcc -std=c99 $F -c "$SOVIETICO/health/health.c" -o sovietico_health.o
gcc -std=c99 $F -c "$SOVIETICO/health/reading.c" -o sovietico_reading.o
gcc -std=c99 $F "$SOVIETICO/health/test_logic.c" sovietico_health.o sovietico_reading.o -o sovietico_test
run sovietico_test
for t in oil/test_pressure_host basic/test_basic_host gauges/test_gauges_host bars/test_bars_host classic/test_classic_host; do
    g++ -std=c++03 $F "$SOVIETICO/$t.cpp" sovietico_health.o sovietico_reading.o -o sovietico_test
    run sovietico_test
done
g++ -std=c++11 $F -pthread $DIDS "$SOVIETICO/page/test_screen_host.cpp" "$SOVIETICO/reader/files.cpp" \
    sovietico_health.o sovietico_reading.o -o test_sovietico_page
run test_sovietico_page
CYLINDERS="$ROOT/apps/cylinder-balance"
for t in balance/test_readings_host classic/test_classic_host; do
    g++ -std=c++03 $F "$CYLINDERS/$t.cpp" -o cylinders_test
    run cylinders_test
done
g++ -std=c++11 $F -pthread $DIDS -DSPORT_PAGE_RAW_LIMIT=0xFFFFFFFFu "$CYLINDERS/page/test_balance_page_host.cpp" \
    "$CYLINDERS/reader/files.cpp" -o test_balance_page
run test_balance_page
FAULTS="$ROOT/apps/fault-codes/page"
g++ -std=c++03 $F "$FAULTS/test_records_host.cpp" "$FAULTS/records.cpp" "$FAULTS/result.cpp" \
    -o test_fault_records_host
run test_fault_records_host
g++ -std=c++03 $F "$FAULTS/test_permission_host.cpp" -o test_fault_permission_host
run test_fault_permission_host
for test in test_page_host test_page_review_host; do
    g++ -std=c++03 $F -pthread -Wl,--wrap=clock_gettime,--wrap=unlink \
        -Wl,--wrap=pthread_cond_timedwait,--wrap=pthread_mutex_lock \
        "$FAULTS/$test.cpp" "$FAULTS/records.cpp" "$FAULTS/result.cpp" "$FAULTS/page.cpp" \
        "$FAULTS/subscriptions.cpp" "$FAULTS/draw.cpp" "$FAULTS/draw_detail.cpp" "$FAULTS/screen_calls.cpp" "$FAULTS/operations.cpp" "$FAULTS/timers.cpp" -o "$test"
    run "$test"
done
sh "$ROOT/apps/fault-codes/reader/test_host.sh"
XDRIVE="$ROOT/apps/xdrive"
sed 's|/fs/ram3/||' "$XDRIVE/ram_files.h" > xdrive_ram_files.h
for t in test_status_host test_control_host test_hints_host test_retry_host test_wait_host test_manual_host test_manual_car_host test_gearbox_host; do
    g++ -std=c++11 $F -pthread -include xdrive_ram_files.h "$XDRIVE/page/$t.cpp" -o "$t"
    run "$t"
done
S="$XDRIVE/switch"
U="$ROOT/platform/unit-tunnel"
g++ -std=c++11 $F -I"$ROOT/platform/most-dsi" "$S/test_conditions_host.cpp" "$U/exchange.cpp" -o test_conditions
run test_conditions
g++ -std=c++11 $F -I"$ROOT/platform/most-dsi" -pthread -include xdrive_ram_files.h \
    "$S/test_operation_host.cpp" "$S/operation.cpp" "$S/check.cpp" "$S/report.cpp" \
    "$U/tunnel.cpp" "$U/tunnel_events.cpp" "$U/exchange.cpp" "$ROOT/platform/most-dsi/most/client.cpp" -o test_operation
run test_operation > operation.log 2>&1 || { cat operation.log; exit 1; }
tail -1 operation.log
g++ -std=c++11 $F -I"$ROOT/platform/most-dsi" -pthread -include xdrive_ram_files.h \
    "$S/test_manual_host.cpp" "$S/operation.cpp" "$S/report.cpp" \
    "$U/tunnel.cpp" "$U/tunnel_events.cpp" "$U/exchange.cpp" "$ROOT/platform/most-dsi/most/client.cpp" -o test_manual_switch
run test_manual_switch > operation.log 2>&1 || { cat operation.log; exit 1; }
tail -1 operation.log
DASH="$ROOT/apps/my-dash"
sed 's|/fs/ram3/||' "$DASH/ram_files.h" > my_dash_ram_files.h
for t in test_panel_host test_schedule_host test_buttons_host test_mhd_host; do
    g++ -std=c++11 $F -pthread $DIDS -include my_dash_ram_files.h "$DASH/page/$t.cpp" "$DASH/reader/files.cpp" -o "$t"
    run "$t"
done
S="$DASH/switch"
g++ -std=c++11 $F -I"$ROOT/platform/most-dsi" -pthread -include my_dash_ram_files.h \
    "$S/test_operation_host.cpp" "$S/operation.cpp" "$S/active_map.cpp" \
    "$S/tunnel.cpp" "$S/tunnel_events.cpp" "$S/exchange.cpp" "$ROOT/platform/most-dsi/most/client.cpp" -o test_dash_switch
run test_dash_switch > dash_switch.log 2>&1 || { cat dash_switch.log; exit 1; }
tail -1 dash_switch.log
CONTROL="$ROOT/platform/engine-control"
for t in test_request_host test_lasting_host test_active_host; do
    g++ -std=c++11 $F -I"$ROOT/platform/most-dsi" "$ROOT/platform/control-page/$t.cpp" -o "$t"
    run "$t"
done
for kind in MHD FLAP; do
    commands=$([ $kind = MHD ] && echo "$ROOT/apps/mhd/commands.cpp" || echo "$CONTROL/test_commands.cpp")
    g++ -std=c++11 $F -I"$ROOT/platform/most-dsi" -pthread -DTEST_$kind "$CONTROL/test_operation_host.cpp" \
        "$CONTROL/operation.cpp" "$CONTROL/active.cpp" "$commands" "$U/tunnel.cpp" "$U/tunnel_events.cpp" \
        "$U/exchange.cpp" "$ROOT/platform/most-dsi/most/client.cpp" -o test_engine_control
    run test_engine_control > operation.log 2>&1 || { cat operation.log; exit 1; }
    tail -1 operation.log
done
echo "all host tests passed"
