// SPDX-License-Identifier: GPL-3.0-only
// receives files from GitHub, piece by piece into a file that Node reads while it grows
import Foundation

final class Downloads: NSObject, URLSessionDataDelegate {
    struct Failure: LocalizedError {
        let errorDescription: String?
    }

    private final class Transfer {
        let id: String
        let file: FileHandle
        var answered: ((Result<Int, Error>) -> Void)?
        var ended: ((Error?) -> Void)?
        var refused: Error?

        init(id: String, file: FileHandle, answered: @escaping (Result<Int, Error>) -> Void) {
            self.id = id
            self.file = file
            self.answered = answered
        }
    }

    private static let offline: Set<URLError.Code> = [
        .notConnectedToInternet, .cannotFindHost, .dnsLookupFailed, .cannotConnectToHost, .timedOut,
        .dataNotAllowed, .internationalRoamingOff,
    ]
    // everything below runs on this queue, so no two callbacks meet
    private let queue = DispatchQueue(label: "dev.mynbt.downloads")
    private var transfers: [Int: Transfer] = [:]
    private var tasks: [String: URLSessionTask] = [:]
    private var results: [String: Error?] = [:]
    private lazy var session: URLSession = {
        let calls = OperationQueue()
        calls.underlyingQueue = queue
        return URLSession(configuration: .ephemeral, delegate: self, delegateQueue: calls)
    }()

    static func allowed(_ url: URL) -> Bool {
        guard url.scheme == "https", let host = url.host, url.port == nil, url.user == nil else { return false }
        return host == "github.com" || host == "api.github.com" || host.hasSuffix(".githubusercontent.com")
    }

    func start(id: String, url: URL, headers: [String: String], file: URL,
               answered: @escaping (Result<Int, Error>) -> Void) {
        queue.async { [self] in
            do {
                let handle = try FileHandle(forWritingTo: file)
                var request = URLRequest(url: url)
                headers.forEach { request.setValue($1, forHTTPHeaderField: $0) }
                let task = session.dataTask(with: request)
                transfers[task.taskIdentifier] = Transfer(id: id, file: handle, answered: answered)
                tasks[id] = task
                task.resume()
            } catch {
                answered(.failure(error))
            }
        }
    }

    func whenEnded(id: String, ended: @escaping (Error?) -> Void) {
        queue.async { [self] in
            if let result = results.removeValue(forKey: id) { return ended(result) }
            guard let task = tasks[id], let transfer = transfers[task.taskIdentifier] else {
                return ended(Failure(errorDescription: "Unknown download."))
            }
            transfer.ended = ended
        }
    }

    func cancel(id: String, done: @escaping () -> Void) {
        queue.async { [self] in
            tasks[id]?.cancel()
            results.removeValue(forKey: id)
            done()
        }
    }

    func urlSession(_ session: URLSession, task: URLSessionTask, willPerformHTTPRedirection response: HTTPURLResponse,
                    newRequest request: URLRequest, completionHandler: @escaping (URLRequest?) -> Void) {
        if let url = request.url, Self.allowed(url) { return completionHandler(request) }
        transfers[task.taskIdentifier]?.refused = Failure(errorDescription: "The download was sent to another host.")
        completionHandler(nil)
        task.cancel()
    }

    func urlSession(_ session: URLSession, dataTask: URLSessionDataTask, didReceive response: URLResponse,
                    completionHandler: @escaping (URLSession.ResponseDisposition) -> Void) {
        guard let transfer = transfers[dataTask.taskIdentifier], transfer.refused == nil else {
            return completionHandler(.cancel)
        }
        transfer.answered?(.success((response as? HTTPURLResponse)?.statusCode ?? 0))
        transfer.answered = nil
        completionHandler(.allow)
    }

    func urlSession(_ session: URLSession, dataTask: URLSessionDataTask, didReceive data: Data) {
        guard let transfer = transfers[dataTask.taskIdentifier] else { return }
        do {
            try transfer.file.write(contentsOf: data)
        } catch {
            transfer.refused = error
            dataTask.cancel()
        }
    }

    func urlSession(_ session: URLSession, task: URLSessionTask, didCompleteWithError error: Error?) {
        guard let transfer = transfers.removeValue(forKey: task.taskIdentifier) else { return }
        tasks.removeValue(forKey: transfer.id)
        try? transfer.file.close()
        let isOffline = (error as? URLError).map { Self.offline.contains($0.code) } ?? false
        let shown = transfer.refused ?? (isOffline ? Failure(errorDescription: "offline") : error)
        if let answered = transfer.answered {
            answered(.failure(shown ?? Failure(errorDescription: "GitHub did not answer.")))
        } else if let ended = transfer.ended {
            ended(shown)
        } else {
            results[transfer.id] = shown
        }
    }
}
