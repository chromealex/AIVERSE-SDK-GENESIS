// The desktop application of GENESIS for macOS: a window with the site and, beside it in the same process, the server that hands it the files of the
// bundle. Nothing needs a net; with one, finer heights, further towns and fresh airliners come over it. docs/desktop.md
//
//   GENESIS_DATA=dir       the data, when they are not in the bundle
//   GENESIS_OFFLINE=1      as if there were no net
//   GENESIS_DRIVE=1        for checks: every line of the input is a JSON string with JavaScript, or "shot:/path.png"; every answer is a line of JSON
import AppKit
import Network
import WebKit

let ENV = ProcessInfo.processInfo.environment
let ROOT = URL(fileURLWithPath: ENV["GENESIS_DATA"] ?? Bundle.main.resourcePath! + "/site").standardizedFileURL
let TYPES = ["html": "text/html; charset=utf-8", "js": "text/javascript; charset=utf-8", "css": "text/css; charset=utf-8", "json": "application/json", "wasm": "application/wasm", "svg": "image/svg+xml", "webp": "image/webp",
             "jpg": "image/jpeg", "png": "image/png", "mp3": "audio/mpeg", "woff2": "font/woff2", "txt": "text/plain; charset=utf-8"]

// ---- the net: asked only for what is not at hand -------------------------------------------------------------
// A slow net is worse than none: hundreds of tiles stand between a place and its picture. So the disk answers until the net has shown that it is
// quick, four answers in a row within `prompt`; a few slow ones, and the disk answers again. While it does, one request at a time tries the net.
// It is taken up only in a pause between two places: a measured tile beside one grown from a wide one stands as a cliff.
final class Net {
    private final class Box { var got: (HTTPURLResponse, Data)? }
    static let shared = Net()
    private let watch = NWPathMonitor(), lock = NSLock(), session: URLSession
    private var there = false, trust = 0, quick = false, trying = false, tried = Date.distantPast, asked = Date.distantPast
    static let prompt = 0.4, patience = 1.5
    private init() {
        let c = URLSessionConfiguration.ephemeral; c.urlCache = nil; c.timeoutIntervalForRequest = 6; c.timeoutIntervalForResource = 20; c.httpMaximumConnectionsPerHost = 8; session = URLSession(configuration: c)
        watch.pathUpdateHandler = { [self] p in lock.lock(); there = p.status == .satisfied; trust = 0; quick = false; lock.unlock(); if p.status == .satisfied { probe(4) } }; watch.start(queue: .global())
    }
    /// Known before the first descent: a few small tiles one after another.
    private func probe(_ n: Int) {
        guard n > 0, ENV["GENESIS_OFFLINE"] == nil, let u = URL(string: Server.far["heights"]! + "terrarium/\(n)/1/1.png") else { return }
        let begun = Date(); session.dataTask(with: u) { [self] _, r, _ in judge(r == nil ? 99 : Date().timeIntervalSince(begun)); probe(n - 1) }.resume()
    }
    private func judge(_ seconds: Double) {
        lock.lock(); trust = seconds < Net.prompt ? min(4, trust + 1) : max(0, trust - 1); if trust == 0 { quick = false }; lock.unlock()
    }
    /// Only from a quick net, and even then not for long; nil: the disk has to do.
    func get(_ url: String, range: String? = nil) -> (HTTPURLResponse, Data)? {
        lock.lock(); let now = Date(); if trust == 4 && now.timeIntervalSince(asked) > 5 { quick = true }; asked = now
        let open = there && ENV["GENESIS_OFFLINE"] == nil, go = open && quick, test = open && !quick && !trying && now.timeIntervalSince(tried) > 3; if test { trying = true; tried = now }; lock.unlock()
        guard go || test, let u = URL(string: url) else { return nil }
        var q = URLRequest(url: u); if let range { q.setValue(range, forHTTPHeaderField: "Range") }
        let done = DispatchSemaphore(value: 0), begun = Date(), box = Box()
        let task = session.dataTask(with: q) { [self] d, r, _ in
            if test { judge(r == nil ? 99 : Date().timeIntervalSince(begun)); lock.lock(); trying = false; lock.unlock(); return }
            if let r = r as? HTTPURLResponse, let d, r.statusCode < 300 { box.got = (r, d) }; done.signal() }
        task.resume(); if test { return nil }
        let came = done.wait(timeout: .now() + Net.patience) == .success; if !came { task.cancel() }
        judge(came && task.error == nil ? Date().timeIntervalSince(begun) : 99); return came ? box.got : nil
    }
}

// ---- the server: files of the bundle and the four addresses of far/ (serve.mjs has the same) ----------------
final class Server {
    static let far = ["heights": "https://s3.amazonaws.com/elevation-tiles-prod/", "map": "https://overturemaps-extras-us-west-2.s3.us-west-2.amazonaws.com/", "aircraft": "https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/aircraft/aircraft.bin"]
    private(set) var port: UInt16 = 0
    private var listening: Int32 = -1
    init() {
        if genesis_relief_open(ROOT.appendingPathComponent("far/relief.bin").path) == 0 { NSLog("no heights") }; if genesis_towns_open(ROOT.appendingPathComponent("far/towns.bin").path) == 0 { NSLog("no towns") }; signal(SIGPIPE, SIG_IGN)
    }
    /// The same port every time, or the choices the page remembers would be lost; another only when it is taken.
    func start() -> Bool {
        for p in Array(UInt16(47151)...47170) + [0] {
            let s = socket(AF_INET, SOCK_STREAM, 0); var yes: Int32 = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &yes, 4)
            var a = sockaddr_in(); a.sin_len = UInt8(MemoryLayout<sockaddr_in>.size); a.sin_family = sa_family_t(AF_INET); a.sin_port = p.bigEndian; a.sin_addr.s_addr = inet_addr("127.0.0.1")
            let ok = withUnsafePointer(to: &a) { $0.withMemoryRebound(to: sockaddr.self, capacity: 1) { bind(s, $0, socklen_t(MemoryLayout<sockaddr_in>.size)) } } == 0 && listen(s, 128) == 0
            if !ok { close(s); continue }
            var n = socklen_t(MemoryLayout<sockaddr_in>.size); _ = withUnsafeMutablePointer(to: &a) { $0.withMemoryRebound(to: sockaddr.self, capacity: 1) { getsockname(s, $0, &n) } }
            port = UInt16(bigEndian: a.sin_port); listening = s
            let t = Thread { [self] in while true { let c = accept(listening, nil, nil); if c < 0 { usleep(10000); continue }; let w = Thread { [self] in talk(c); close(c) }; w.stackSize = 1 << 19; w.qualityOfService = .userInitiated; w.start() } }
            t.qualityOfService = .userInitiated; t.start(); return true
        }
        return false
    }
    private func talk(_ c: Int32) {
        var yes: Int32 = 1; setsockopt(c, IPPROTO_TCP, TCP_NODELAY, &yes, 4)
        var held = Data(), part = [UInt8](repeating: 0, count: 16384); let end = Data("\r\n\r\n".utf8)
        while true {
            while held.range(of: end) == nil { let n = recv(c, &part, part.count, 0); if n <= 0 || held.count > 65536 { return }; held.append(contentsOf: part[0..<n]) }
            let cut = held.range(of: end)!, lines = String(decoding: held[held.startIndex..<cut.lowerBound], as: UTF8.self).components(separatedBy: "\r\n"); held = Data(held[cut.upperBound...])
            let ask = lines[0].split(separator: " "); var head: [String: String] = [:]
            for l in lines.dropFirst() { if let i = l.firstIndex(of: ":") { head[l[..<i].lowercased()] = l[l.index(after: i)...].trimmingCharacters(in: .whitespaces) } }
            // Only for the window of this application: a page elsewhere that points a name of its own here is refused.
            guard ask.count == 3, head["host"] == "127.0.0.1:\(port)", ask[0] == "GET" || ask[0] == "HEAD" else { _ = send(c, 403, [:], Data(), false); return }
            if !answer(c, String(ask[1]), head["range"], ask[0] == "HEAD") { return }
        }
    }
    private func write(_ c: Int32, _ d: Data) -> Bool { d.withUnsafeBytes { p in var at = 0; while at < p.count { let n = Darwin.send(c, p.baseAddress! + at, p.count - at, 0); if n <= 0 { return false }; at += n }; return true } }
    private func send(_ c: Int32, _ code: Int, _ head: [String: String], _ body: Data, _ bare: Bool, length: Int? = nil) -> Bool {
        var h = "HTTP/1.1 \(code) \(code < 300 ? "OK" : "No")\r\nContent-Length: \(length ?? body.count)\r\nCache-Control: no-store\r\n"; for (k, v) in head { h += "\(k): \(v)\r\n" }
        return write(c, Data((h + "\r\n").utf8)) && (bare || body.isEmpty || write(c, body))
    }
    /// Files that shrink lie packed in the bundle (bundle.py, `press`). The last ones are kept: some are asked for in pieces.
    private let opened: NSCache<NSURL, NSData> = { let c = NSCache<NSURL, NSData>(); c.totalCostLimit = 64 << 20; return c }()
    private func unpacked(_ f: URL) -> Data? {
        if let d = opened.object(forKey: f as NSURL) { return d as Data }
        guard let raw = try? NSData(contentsOf: f.appendingPathExtension("pressed"), options: .alwaysMapped), let d = try? raw.decompressed(using: .zlib) else { return nil }
        opened.setObject(d, forKey: f as NSURL, cost: d.length); return d as Data
    }
    private func answer(_ c: Int32, _ target: String, _ range: String?, _ bare: Bool) -> Bool {
        let cut = target.firstIndex(of: "?") ?? target.endIndex; guard var path = String(target[..<cut]).removingPercentEncoding, path.hasPrefix("/"), !path.contains("/../"), !path.contains("\0") else { return send(c, 404, [:], Data(), bare) }
        let by = "x-amz-meta-x-imagery-sources"
        if path.hasPrefix("/far/heights/terrarium/") {
            let name = path.dropFirst(23).replacingOccurrences(of: ".png", with: ""), q = name.split(separator: "/").compactMap { Int($0) }; guard q.count == 3 else { return send(c, 404, [:], Data(), bare) }
            if let (r, d) = Net.shared.get(Server.far["heights"]! + "terrarium/" + name + ".png") { return send(c, 200, ["Content-Type": "image/png", by: r.value(forHTTPHeaderField: by) ?? ""], d, bare) }
            guard (0...15).contains(q[0]), (0..<1 << q[0]).contains(q[1]), (0..<1 << q[0]).contains(q[2]) else { return send(c, 404, [:], Data(), bare) }
            var d = Data(count: 196608), names = [CChar](repeating: 0, count: 64); d.withUnsafeMutableBytes { genesis_relief(Int32(q[0]), Int32(q[1]), Int32(q[2]), $0.bindMemory(to: UInt8.self).baseAddress!, &names) }
            return send(c, 200, [by: String(cString: names)], d, bare)
        }
        if path.hasPrefix("/far/town/") {
            let q = path.dropFirst(10).split(separator: "/"), n = q.dropFirst().compactMap { Int32($0) }; guard q.count == 4, n.count == 3, let theme = ["buildings", "transportation", "base"].firstIndex(of: String(q[0])), (0...14).contains(n[0]), (0..<1 << n[0]).contains(n[1]), (0..<1 << n[0]).contains(n[2]) else { return send(c, 404, [:], Data(), bare) }
            var p: UnsafeMutablePointer<UInt8>?, size = 0; let kind = genesis_town(Int32(theme), n[0], n[1], n[2], &p, &size); let d = p.map { Data(bytesNoCopy: $0, count: size, deallocator: .free) } ?? Data()
            return send(c, 200, ["x-kind": ["", "whole", "light"][Int(kind)]], d, bare)
        }
        if path.hasPrefix("/far/map/") { guard let (r, d) = Net.shared.get(Server.far["map"]! + path.dropFirst(9) + target[cut...], range: range) else { return send(c, 404, [:], Data(), bare) }; return send(c, r.statusCode, [:], d, bare) }
        if path == "/far/aircraft.bin", let (_, d) = Net.shared.get(Server.far["aircraft"]!) { return send(c, 200, [:], d, bare) }
        if path.hasSuffix("/") { path += "index.html" }
        let f = ROOT.appendingPathComponent(String(path.dropFirst())); var folder: ObjCBool = false
        let whole = FileManager.default.fileExists(atPath: f.path, isDirectory: &folder), found = whole ? nil : unpacked(f); guard whole || found != nil else { return send(c, 404, [:], Data(), bare) }
        if folder.boolValue { return send(c, 301, ["Location": path + "/"], Data(), bare) }
        guard let d = found ?? (try? Data(contentsOf: f, options: .alwaysMapped)) else { return send(c, 404, [:], Data(), bare) }
        var head = ["Content-Type": TYPES[f.pathExtension] ?? "application/octet-stream", "Accept-Ranges": "bytes"]
        if let range, range.hasPrefix("bytes=") {
            let q = range.dropFirst(6).split(separator: "-", omittingEmptySubsequences: false); if q.count == 2, let from = Int(q[0]) {
                let to = min(Int(q[1]) ?? d.count - 1, d.count - 1); if from > to { return send(c, 416, ["Content-Range": "bytes */\(d.count)"], Data(), bare) }
                head["Content-Range"] = "bytes \(from)-\(to)/\(d.count)"; return send(c, 206, head, d.subdata(in: from..<to + 1), bare)
            }
        }
        return send(c, 200, head, d, bare)
    }
}

// ---- the window ---------------------------------------------------------------------------------------------
final class App: NSObject, NSApplicationDelegate, WKNavigationDelegate, WKUIDelegate {
    let server = Server(); var window: NSWindow!, view: WKWebView!, home: URL!
    func applicationDidFinishLaunching(_ n: Notification) {
        guard FileManager.default.fileExists(atPath: ROOT.appendingPathComponent("index.html").path), server.start() else {
            let a = NSAlert(); a.messageText = "GENESIS не запустился"; a.informativeText = "В приложении нет данных или система не дала ему открыть страницу. Скопируйте приложение заново."; a.runModal(); return NSApp.terminate(nil)
        }
        home = URL(string: "http://127.0.0.1:\(server.port)/")!; menu()
        let how = WKWebViewConfiguration(); how.mediaTypesRequiringUserActionForPlayback = []; how.preferences.isElementFullscreenEnabled = true
        if ENV["GENESIS_DRIVE"] != nil { how.websiteDataStore = .nonPersistent() }      // a check leaves nothing on the disk
        // WebKit names eight cores at most, and the page hires the workers for the ground by that number.
        how.userContentController.addUserScript(WKUserScript(source: "Object.defineProperty(Navigator.prototype,'hardwareConcurrency',{get:()=>\(ProcessInfo.processInfo.activeProcessorCount)})", injectionTime: .atDocumentStart, forMainFrameOnly: true))
        view = WKWebView(frame: NSRect(x: 0, y: 0, width: 1440, height: 900), configuration: how); view.navigationDelegate = self; view.uiDelegate = self; view.underPageBackgroundColor = .black; view.allowsMagnification = false
        window = NSWindow(contentRect: view.frame, styleMask: [.titled, .closable, .miniaturizable, .resizable], backing: .buffered, defer: false)
        window.title = "GENESIS"; window.contentView = view; window.backgroundColor = .black; window.minSize = NSSize(width: 820, height: 600); window.appearance = NSAppearance(named: .darkAqua); window.collectionBehavior = [.fullScreenPrimary]
        window.center(); if ENV["GENESIS_DRIVE"] == nil { window.setFrameAutosaveName("main"); window.makeKeyAndOrderFront(nil); NSApp.activate(ignoringOtherApps: true) } else { drive() }
        view.load(URLRequest(url: home))
    }
    func applicationShouldTerminateAfterLastWindowClosed(_ a: NSApplication) -> Bool { true }
    private func menu() {
        let bar = NSMenu(); func add(_ title: String, _ items: [(String, Selector?, String, NSEvent.ModifierFlags)]) {
            let m = NSMenu(title: title), i = NSMenuItem(); for (t, a, k, f) in items { if t.isEmpty { m.addItem(.separator()) } else { let x = NSMenuItem(title: t, action: a, keyEquivalent: k); x.keyEquivalentModifierMask = f; m.addItem(x) } }; i.submenu = m; bar.addItem(i) }
        add("GENESIS", [("О программе GENESIS", #selector(NSApplication.orderFrontStandardAboutPanel(_:)), "", []), ("Источники данных", #selector(credits), "", []), ("Условия использования", #selector(terms), "", []), ("", nil, "", []), ("Скрыть GENESIS", #selector(NSApplication.hide(_:)), "h", .command), ("Завершить GENESIS", #selector(NSApplication.terminate(_:)), "q", .command)])
        add("Правка", [("Вырезать", #selector(NSText.cut(_:)), "x", .command), ("Скопировать", #selector(NSText.copy(_:)), "c", .command), ("Вставить", #selector(NSText.paste(_:)), "v", .command), ("Выбрать все", #selector(NSText.selectAll(_:)), "a", .command)])
        add("Вид", [("На главную", #selector(start), "0", [.command, .shift]), ("Назад", #selector(back), "[", .command), ("Начать заново", #selector(again), "r", .command), ("", nil, "", []), ("Во весь экран", #selector(NSWindow.toggleFullScreen(_:)), "f", [.command, .control])])
        add("Окно", [("Свернуть", #selector(NSWindow.performMiniaturize(_:)), "m", .command), ("Закрыть", #selector(NSWindow.performClose(_:)), "w", .command)])
        NSApp.mainMenu = bar
    }
    @objc func start() { view.load(URLRequest(url: home)) }
    @objc func back() { view.goBack() }
    @objc func again() { view.reload() }
    @objc func credits() { NSWorkspace.shared.open(ROOT.appendingPathComponent("CREDITS.txt")) }
    @objc func terms() { NSWorkspace.shared.open(ROOT.appendingPathComponent("LICENSE.txt")) }

    /// Pages of the application stay in the window, texts open in the editor, all other addresses in the browser of the user.
    private func away(_ u: URL) -> Bool {
        guard u.host == home.host, u.port == home.port else { if ["http", "https", "mailto"].contains(u.scheme ?? "") { NSWorkspace.shared.open(u); return true }; return false }
        if u.pathExtension == "txt" { NSWorkspace.shared.open(ROOT.appendingPathComponent(String(u.path.dropFirst()))); return true }
        return false
    }
    func webView(_ w: WKWebView, decidePolicyFor a: WKNavigationAction, decisionHandler: @escaping (WKNavigationActionPolicy) -> Void) { decisionHandler(a.targetFrame?.isMainFrame != false && a.request.url.map(away) == true ? .cancel : .allow) }
    func webView(_ w: WKWebView, createWebViewWith c: WKWebViewConfiguration, for a: WKNavigationAction, windowFeatures: WKWindowFeatures) -> WKWebView? { if let u = a.request.url, !away(u) { w.load(a.request) }; return nil }
    func webViewWebContentProcessDidTerminate(_ w: WKWebView) { if ENV["GENESIS_DRIVE"] != nil { say(["error": "the page has crashed"]) }; w.reload() }
    // The look with the mouse held: without these two answers the view refuses it.
    @objc(_webViewDidRequestPointerLock:completionHandler:) func lock(_ w: WKWebView, completionHandler: @escaping (Bool) -> Void) { completionHandler(true) }
    @objc(_webViewDidLosePointerLock:) func unlock(_ w: WKWebView) {}

    // ---- checks
    private func say(_ o: [String: Any]) { print(String(data: try! JSONSerialization.data(withJSONObject: o), encoding: .utf8)!); fflush(stdout) }
    private func drive() {
        let covered = NSSelectorFromString("_setWindowOcclusionDetectionEnabled:")      // a covered window would be slowed down to a picture a second
        if view.responds(to: covered) { typealias Set = @convention(c) (AnyObject, Selector, Bool) -> Void; unsafeBitCast(view.method(for: covered), to: Set.self)(view, covered, false) }
        window.orderBack(nil)
        Thread.detachNewThread { [self] in
            while let line = readLine() {
                guard let x = try? JSONSerialization.jsonObject(with: Data(line.utf8), options: .fragmentsAllowed) as? String else { say(["error": "not a JSON string"]); continue }
                let done = DispatchSemaphore(value: 0)
                DispatchQueue.main.async { [self] in
                    if x.hasPrefix("shot:") { view.takeSnapshot(with: nil) { [self] i, e in
                        if let t = i?.tiffRepresentation, let p = NSBitmapImageRep(data: t)?.representation(using: .png, properties: [:]), (try? p.write(to: URL(fileURLWithPath: String(x.dropFirst(5))))) != nil { say(["ok": x]) } else { say(["error": e?.localizedDescription ?? "no picture"]) }; done.signal() }; return }
                    view.callAsyncJavaScript("const r=await (0,eval)(x);return JSON.stringify(r===undefined?null:r)", arguments: ["x": x], in: nil, in: .page) { [self] r in
                        switch r { case .success(let v): say(["ok": v as? String ?? "null"]); case .failure(let e): say(["error": ((e as NSError).userInfo["WKJavaScriptExceptionMessage"] as? String) ?? e.localizedDescription]) }; done.signal() }
                }
                done.wait()
            }
            exit(0)
        }
    }
}
let app = NSApplication.shared, delegate = App(); app.delegate = delegate; app.setActivationPolicy(ENV["GENESIS_DRIVE"] == nil ? .regular : .accessory); app.run()
