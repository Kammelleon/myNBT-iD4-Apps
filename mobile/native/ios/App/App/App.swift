// SPDX-License-Identifier: GPL-3.0-only
// the app's only window
import SwiftUI

@main
struct CapacitorApp: App {
    @UIApplicationDelegateAdaptor(AppDelegate.self) var appDelegate

    var body: some Scene {
        WindowGroup {
            CapacitorView().ignoresSafeArea()
        }
    }
}
