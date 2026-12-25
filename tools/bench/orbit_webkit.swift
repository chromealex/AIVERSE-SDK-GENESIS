// Does examples/atlas/orbit.js draw in Safari's engine? Opens a page in a WKWebView, walks the camera down to a
// few centimetres over the ground under a low sun and saves a picture of every height. Fails on a black one.
//
//   python3 -m http.server 8123 --directory ROOT &      # ROOT holds examples/atlas and the maps
//   swift tools/bench/orbit_webkit.swift http://127.0.0.1:8123/examples/atlas/orbit.js http://127.0.0.1:8123/MAPS/ OUT [lat,lon]
import AppKit
import WebKit

let a = CommandLine.arguments, out = a[3], at = a.count > 4 ? a[4] : "12.0000391,54.00038975"
try? FileManager.default.createDirectory(atPath: out, withIntermediateDirectories: true)
let js = """
const s=document.createElement('script');s.src=orbit;await new Promise((ok,no)=>{s.onload=ok;s.onerror=no;document.head.append(s)});
const c=document.createElement('canvas');c.style.cssText='position:fixed;inset:0;width:100vw;height:100vh';document.body.append(c);
const V=await GenesisOrbit.mount(c,{maps,size:[1600,1000]}), [lat,lon]=at.split(',').map(Number), res=[];
const e=V.gl.getExtension('WEBGL_debug_renderer_info');res.push({gpu:V.gl.getParameter(e?e.UNMASKED_RENDERER_WEBGL:V.gl.RENDERER)});
const low=el=>{const u=V.cam.dir,k=Math.hypot(u[0],u[2]),x=[u[2]/k,0,-u[0]/k],n=[u[1]*x[2]-u[2]*x[1],u[2]*x[0]-u[0]*x[2],u[0]*x[1]-u[1]*x[0]],E=el*Math.PI/180;return u.map((v,i)=>v*Math.sin(E)+Math.cos(E)*(-.5*n[i]+.866*x[i]))};
for(const [d,tilt,el] of [[3000,70,6],[6,75,8],[1,72,28],[.35,68,4],[.09,60,15],[.03,60,20],[.02,30,20]]){
  V.go({lat,lon,distance:d,tilt});V.go({sun:low(el)});
  // As the page does it: heights and tiles arrive some frames later.
  let t=performance.now(),n=0;while(performance.now()-t<4000){V.time+=.016;V.frame(9);n++;await new Promise(r=>setTimeout(r,8));if(n>20&&!V.pending&&!V.fading)break}
  V.frame(9);const p=document.createElement('canvas');p.width=1600;p.height=1000;const x=p.getContext('2d');x.drawImage(c,0,0);const q=x.getImageData(0,0,1600,1000).data;let sum=0,dark=0;for(let i=0;i<q.length;i+=4){const l=q[i]+q[i+1]+q[i+2];sum+=l;if(l<6)dark++}
  res.push({metres:d,sun:el,altitude:V.altitude,frames:n,mean:sum/q.length*4/3,black:dark/q.length*4,error:V.gl.getError(),image:p.toDataURL('image/jpeg',.9)})}
return JSON.stringify(res);
"""
final class Page: NSObject, WKNavigationDelegate {
    func webView(_ w: WKWebView, didFinish n: WKNavigation!) {
        w.callAsyncJavaScript(js, arguments: ["orbit": a[1], "maps": a[2], "at": at], in: nil, in: .page) { r in
            guard case .success(let v) = r, let t = v as? String, let l = try? JSONSerialization.jsonObject(with: Data(t.utf8)) as? [[String: Any]] else { print("failed:", r); exit(1) }
            var bad = false
            for var x in l {
                if let i = x.removeValue(forKey: "image") as? String, let d = Data(base64Encoded: String(i.split(separator: ",")[1])) { try? d.write(to: URL(fileURLWithPath: "\(out)/\(x["metres"]!).jpg")) }
                if let k = x["black"] as? Double, k > 0.5 { bad = true }
                print(x)
            }
            exit(bad ? 1 : 0)
        }
    }
}
let app = NSApplication.shared; app.setActivationPolicy(.accessory)
let view = WKWebView(frame: NSRect(x: 0, y: 0, width: 1600, height: 1000)), page = Page(); view.navigationDelegate = page
let u = URL(string: a[1])!; view.loadHTMLString("<!doctype html><body style='margin:0;background:#000'>", baseURL: URL(string: "\(u.scheme!)://\(u.host!):\(u.port ?? 80)/"))
DispatchQueue.main.asyncAfter(deadline: .now() + 150) { print("too slow"); exit(2) }
app.run()
