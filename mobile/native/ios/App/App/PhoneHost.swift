// SPDX-License-Identifier: GPL-3.0-only
// what the Manager's code asks the phone's system for
import Capacitor
import UIKit

@objc(PhoneHost)
class PhoneHost: CAPPlugin, CAPBridgedPlugin {
    let identifier = "PhoneHost"
    let jsName = "PhoneHost"
    let pluginMethods: [CAPPluginMethod] = [
        "download", "downloadEnd", "cancelDownload", "share", "openLink", "openSettings", "confirmForceClose",
    ].map { CAPPluginMethod(name: $0, returnType: CAPPluginReturnPromise) }
    private let downloads = Downloads()

    @objc func download(_ call: CAPPluginCall) {
        // a .json file holds a question, and only confirmForceClose may write its answer
        guard let id = call.getString("id"), let file = ownFile(call), file.pathExtension.isEmpty,
              let url = call.getString("url").flatMap(URL.init), Downloads.allowed(url) else {
            return call.reject("Only GitHub is allowed for downloads.")
        }
        let headers = call.getObject("headers")?.compactMapValues { $0 as? String } ?? [:]
        downloads.start(id: id, url: url, headers: headers, file: file) { result in
            switch result {
            case .success(let status): call.resolve(["status": status])
            case .failure(let error): call.reject(error.localizedDescription)
            }
        }
    }

    @objc func downloadEnd(_ call: CAPPluginCall) {
        downloads.whenEnded(id: call.getString("id") ?? "") { error in
            if let error { call.reject(error.localizedDescription) } else { call.resolve() }
        }
    }

    @objc func cancelDownload(_ call: CAPPluginCall) {
        downloads.cancel(id: call.getString("id") ?? "") { call.resolve() }
    }

    @objc func share(_ call: CAPPluginCall) {
        guard let file = ownFile(call) else { return call.reject("That file is not there.") }
        DispatchQueue.main.async { [weak self] in
            guard let page = self?.bridge?.viewController else { return call.reject("The app has no window.") }
            let files = Self.files(in: file)
            if files.isEmpty { return call.reject("There is nothing to share.") }
            let sheet = UIActivityViewController(activityItems: files, applicationActivities: nil)
            sheet.popoverPresentationController?.sourceView = page.view
            let middle = page.view.bounds.midX
            sheet.popoverPresentationController?.sourceRect = CGRect(x: middle, y: 60, width: 1, height: 1)
            page.present(sheet, animated: true) { call.resolve() }
        }
    }

    // many apps take files but no folder
    private static func files(in place: URL) -> [URL] {
        let isFolder = (try? place.resourceValues(forKeys: [.isDirectoryKey]))?.isDirectory == true
        guard isFolder else { return [place] }
        let found = FileManager.default.enumerator(at: place, includingPropertiesForKeys: [.isRegularFileKey])
        return (found?.allObjects as? [URL] ?? []).filter {
            (try? $0.resourceValues(forKeys: [.isRegularFileKey]))?.isRegularFile == true
        }
    }

    @objc func openLink(_ call: CAPPluginCall) {
        guard let url = call.getString("url").flatMap(URL.init), url.scheme == "https", url.host == "github.com" else {
            return call.reject("Unknown link.")
        }
        open(url, call)
    }

    @objc func openSettings(_ call: CAPPluginCall) {
        guard let url = URL(string: UIApplication.openSettingsURLString) else { return call.reject("No settings.") }
        open(url, call)
    }

    private func open(_ url: URL, _ call: CAPPluginCall) {
        DispatchQueue.main.async {
            UIApplication.shared.open(url) { done in
                if done { call.resolve() } else { call.reject("The phone could not open it.") }
            }
        }
    }

    // only files below the app's own documents
    private func ownFile(_ call: CAPPluginCall) -> URL? {
        guard let path = call.getString("path"),
              let documents = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask).first else {
            return nil
        }
        let file = URL(fileURLWithPath: path).resolvingSymlinksInPath()
        let own = documents.resolvingSymlinksInPath().path + "/"
        return file.path.hasPrefix(own) && FileManager.default.fileExists(atPath: file.path) ? file : nil
    }
}

// the question before SSH is closed on a unit without a saved state; the only place that shows the full VIN
extension PhoneHost {
    private struct Unit: Decodable {
        let vin: String
        let address: String
    }

    @objc func confirmForceClose(_ call: CAPPluginCall) {
        guard let file = ownFile(call), let data = try? Data(contentsOf: file),
              let unit = try? JSONDecoder().decode(Unit.self, from: data) else {
            return call.reject("The question could not be read.")
        }
        let detail = "This phone has no saved original state for this unit (\(unit.address)). " +
            "Forcing debug access off may interrupt other sessions and leave you without remote access, " +
            "and the Manager cannot undo another tool's changes. Park with the ignition on, keep the ENET cable " +
            "connected and finish other diagnostic work first."
        ask("Close SSH on VIN \(unit.vin)?", detail, yes: "Continue") { [weak self] first in
            guard first, let self else { return Self.answer(false, file, call) }
            self.ask("Close SSH?", "I understand this forces SSH off to the standard locked state.",
                     yes: "Close SSH") { Self.answer($0, file, call) }
        }
    }

    private static func answer(_ confirmed: Bool, _ file: URL, _ call: CAPPluginCall) {
        do {
            try Data("{\"confirmed\":\(confirmed)}".utf8).write(to: file)
            call.resolve()
        } catch {
            call.reject("The answer could not be saved.")
        }
    }

    private func ask(_ title: String, _ text: String, yes: String, answer: @escaping (Bool) -> Void) {
        DispatchQueue.main.async { [weak self] in
            guard let page = self?.bridge?.viewController, page.presentedViewController == nil else {
                return answer(false)
            }
            let question = UIAlertController(title: title, message: text, preferredStyle: .alert)
            question.addAction(UIAlertAction(title: "Cancel", style: .cancel) { _ in answer(false) })
            question.addAction(UIAlertAction(title: yes, style: .destructive) { _ in answer(true) })
            page.present(question, animated: true)
        }
    }
}
