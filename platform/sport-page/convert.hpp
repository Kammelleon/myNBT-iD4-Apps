// SPDX-License-Identifier: GPL-3.0-only
// metric readings in imperial units for display, rounded half away from zero
#ifndef PLATFORM_SPORT_PAGE_CONVERT_HPP
#define PLATFORM_SPORT_PAGE_CONVERT_HPP

namespace units {
// value * numerator / denominator, rounded; the products stay inside 32 bits for page readings
inline int scaled(int value, int numerator, int denominator) {
    const int product = value * numerator;
    return (product + (product < 0 ? -denominator / 2 : denominator / 2)) / denominator;
}

// 1 mile is 1.609344 km
inline int mph(int kmh) { return scaled(kmh, 15625, 25146); }
inline int fahrenheit(int celsius) { return scaled(celsius, 9, 5) + 32; }
// 1 Nm is 0.737562 lb-ft
inline int pound_feet(int nm) { return scaled(nm, 7376, 10000); }
// tenths of a Celsius degree change in tenths of a Fahrenheit degree change
inline int fahrenheit_change(int tenths) { return scaled(tenths, 9, 5); }
}
#endif
