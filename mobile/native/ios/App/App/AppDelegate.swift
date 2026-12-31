// SPDX-License-Identifier: GPL-3.0-only
// keeps the screen on while the app is open, and the app's files out of backups because they can tell the VIN
import UIKit

class AppDelegate: NSObject, UIApplicationDelegate {
    func application(_ application: UIApplication,
                     didFinishLaunchingWithOptions options: [UIApplication.LaunchOptionsKey: Any]?) -> Bool {
        // a locked phone loses the connection to the head unit
        application.isIdleTimerDisabled = true
        keepFilesOutOfBackups()
        return true
    }

    private func keepFilesOutOfBackups() {
        let documents = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)[0]
        var files = documents.appendingPathComponent("manager", isDirectory: true)
        try? FileManager.default.createDirectory(at: files, withIntermediateDirectories: true)
        var values = URLResourceValues()
        values.isExcludedFromBackup = true
        try? files.setResourceValues(values)
    }

    func application(_ application: UIApplication, configurationForConnecting session: UISceneSession,
                     options: UIScene.ConnectionOptions) -> UISceneConfiguration {
        let configuration = UISceneConfiguration(name: nil, sessionRole: session.role)
        configuration.delegateClass = SceneDelegate.self
        return configuration
    }
}
