// A page in Safari's engine that another program drives: every line of its input is JavaScript for the page, every answer a line of JSON.
// The page has its own processes, so its memory is not mixed with that of the reader's Safari. Used by world_memory.mjs --webkit.
//   swift tools/bench/webkit_host.swift URL SCRIPT_BEFORE_THE_PAGE.js WIDTH HEIGHT
// `:weigh` instead of JavaScript: megabytes of the page's process and of its video process, as `footprint` counts them.
import AppKit
import WebKit

setvbuf(stdout, nil, _IOLBF, 0)
let a = CommandLine.arguments, size = NSRect(x: 0, y: 0, width: Double(a[3])!, height: Double(a[4])!)
func say(_ o: [String: Any]) { if let d = try? JSONSerialization.data(withJSONObject: o) { print(String(data: d, encoding: .utf8)!) } }
func footprint(_ pid: Int) -> [String: Double] {
    let p = Process(), out = Pipe(); p.executableURL = URL(fileURLWithPath: "/usr/bin/footprint"); p.arguments = ["-p", String(pid)]; p.standardOutput = out; p.standardError = FileHandle.nullDevice
    guard pid > 0, (try? p.run()) != nil else { return [:] }
    let t = String(data: out.fileHandleForReading.readDataToEndOfFile(), encoding: .utf8) ?? ""; p.waitUntilExit(); var o: [String: Double] = [:]
    let unit = ["B": 1e-6, "KB": 1024e-6, "MB": 1.048576, "GB": 1073.741824]
    for (key, mark) in [("now", "Footprint:"), ("peak", "phys_footprint_peak:")] {
        guard let r = t.range(of: mark) else { continue }; let w = t[r.upperBound...].split(whereSeparator: { $0 == " " || $0 == "\n" }).prefix(2).map(String.init)
        if w.count == 2, let v = Double(w[0]) { o[key] = (v * (unit[w[1]] ?? 1)).rounded() }
    }
    return o
}
final class Page: NSObject, WKNavigationDelegate {
    func webView(_ w: WKWebView, didFinish n: WKNavigation!) { say(["loaded": true]) }
    func webView(_ w: WKWebView, didFail n: WKNavigation!, withError e: Error) { say(["error": e.localizedDescription]); exit(1) }
    func webView(_ w: WKWebView, didFailProvisionalNavigation n: WKNavigation!, withError e: Error) { say(["error": e.localizedDescription]); exit(1) }
    func webViewWebContentProcessDidTerminate(_ w: WKWebView) { say(["error": "the page has crashed", "crashed": true]); exit(1) }
}
let app = NSApplication.shared; app.setActivationPolicy(.accessory)
let c = WKWebViewConfiguration(); c.websiteDataStore = .nonPersistent()
c.userContentController.addUserScript(WKUserScript(source: (try? String(contentsOfFile: a[2], encoding: .utf8)) ?? "", injectionTime: .atDocumentStart, forMainFrameOnly: true))
let window = NSWindow(contentRect: size, styleMask: [.titled], backing: .buffered, defer: false), view = WKWebView(frame: size, configuration: c), page = Page()
window.title = "GENESIS: memory check"; window.contentView = view; view.navigationDelegate = page
if view.responds(to: Selector(("_setWindowOcclusionDetectionEnabled:"))) { view.setValue(false, forKey: "windowOcclusionDetectionEnabled") }      // behind other windows it goes on drawing
window.orderBack(nil); view.load(URLRequest(url: URL(string: a[1])!))
func pid(_ key: String) -> Int { view.responds(to: Selector((key))) ? (view.value(forKey: key) as? Int ?? 0) : 0 }
Thread.detachNewThread {
    while let line = readLine() {
        let done = DispatchSemaphore(value: 0)
        DispatchQueue.main.async {
            if line == ":weigh" {
                let web = pid("_webProcessIdentifier"), gpu = pid("_gpuProcessIdentifier")
                DispatchQueue.global().async { say(["value": ["renderer": footprint(web), "gpu": footprint(gpu), "pids": [web, gpu]]]); done.signal() }; return
            }
            view.callAsyncJavaScript("return JSON.stringify([await (async()=>(" + line + "))()])", arguments: [:], in: nil, in: .page) { r in
                switch r {
                case .success(let v): say(["value": ((try? JSONSerialization.jsonObject(with: Data((v as? String ?? "[null]").utf8))) as? [Any])?.first ?? NSNull()])
                case .failure(let e): say(["error": ((e as NSError).userInfo["WKJavaScriptExceptionMessage"] as? String) ?? e.localizedDescription])
                }
                done.signal()
            }
        }
        done.wait()
    }
    exit(0)
}
app.run()
