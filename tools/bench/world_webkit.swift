// A page in Safari's engine, driven line by line: tools/bench/world_pace.mjs --webkit starts it and talks to it.
//
//   swiftc -O tools/bench/world_webkit.swift -o OUT/world_webkit && OUT/world_webkit URL [width height] [script run before the page's own]
//
// Every line of the input is a JSON string with JavaScript, every answer is one line: {"ok":...} or {"error":"..."}. It ends with its input.
// The window stands behind all others and draws all the same; the private store keeps it apart from the user's Safari.
import AppKit
import WebKit

let a = CommandLine.arguments, width = a.count > 3 ? Double(a[2])! : 2200, height = a.count > 3 ? Double(a[3])! : 1250
func say(_ o: [String: Any]) { print(String(data: try! JSONSerialization.data(withJSONObject: o), encoding: .utf8)!); fflush(stdout) }
final class Page: NSObject, WKNavigationDelegate, WKUIDelegate {
    func webViewWebContentProcessDidTerminate(_ w: WKWebView) { say(["error": "the page has crashed"]); exit(3) }
    func webView(_ w: WKWebView, didFail n: WKNavigation!, withError e: Error) { say(["error": e.localizedDescription]); exit(4) }
    func webView(_ w: WKWebView, didFailProvisionalNavigation n: WKNavigation!, withError e: Error) { say(["error": e.localizedDescription]); exit(4) }
}
let app = NSApplication.shared; app.setActivationPolicy(.accessory)
let how = WKWebViewConfiguration(), page = Page(); how.websiteDataStore = .nonPersistent()
if a.count > 4 { how.userContentController.addUserScript(WKUserScript(source: a[4], injectionTime: .atDocumentStart, forMainFrameOnly: true)) }
let view = WKWebView(frame: NSRect(x: 0, y: 0, width: width, height: height), configuration: how); view.navigationDelegate = page
let window = NSWindow(contentRect: view.frame, styleMask: [.titled], backing: .buffered, defer: false); window.title = "GENESIS bench"; window.contentView = view
// A covered window would be slowed down to a picture a second.
let covered = NSSelectorFromString("_setWindowOcclusionDetectionEnabled:")
if view.responds(to: covered) { typealias Set = @convention(c) (AnyObject, Selector, Bool) -> Void; unsafeBitCast(view.method(for: covered), to: Set.self)(view, covered, false) }
window.orderBack(nil); view.load(URLRequest(url: URL(string: a[1])!, cachePolicy: .reloadIgnoringLocalCacheData))
let awake = ProcessInfo.processInfo.beginActivity(options: [.userInitiated, .latencyCritical], reason: "bench")
Thread.detachNewThread {
    while let line = readLine() {
        guard let x = try? JSONSerialization.jsonObject(with: Data(line.utf8), options: .fragmentsAllowed) as? String else { say(["error": "not a JSON string"]); continue }
        let done = DispatchSemaphore(value: 0)
        DispatchQueue.main.async {
            view.callAsyncJavaScript("const r=await (0,eval)(x);return JSON.stringify(r===undefined?null:r)", arguments: ["x": x], in: nil, in: .page) { r in
                switch r {
                case .success(let v): say(["ok": v as? String ?? "null"])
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
