// SPDX-License-Identifier: GPL-3.0-only
// shows the app's page and gives it the phone's own functions
import Capacitor
import SwiftUI

class PageController: CAPBridgeViewController {
    override func capacitorDidLoad() {
        bridge?.registerPluginInstance(PhoneHost())
    }
}

struct CapacitorView: UIViewControllerRepresentable {
    func makeUIViewController(context: Context) -> PageController { PageController() }
    func updateUIViewController(_ controller: PageController, context: Context) {}
}
