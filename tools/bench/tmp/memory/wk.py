import gi,sys,time,os,re,json,threading
gi.require_version('WebKit2','4.1'); gi.require_version('Gtk','3.0')
from gi.repository import WebKit2,Gtk,GLib
url,secs,start=sys.argv[1],float(sys.argv[2]),sys.argv[3]
w=Gtk.OffscreenWindow() if os.environ.get('OFF') else Gtk.Window(); w.set_default_size(393,760)
m=WebKit2.UserContentManager(); m.add_script(WebKit2.UserScript.new(open('/root/ct/prof/init.js').read(),WebKit2.UserContentInjectedFrames.TOP_FRAME,WebKit2.UserScriptInjectionTime.START,None,None))
v=WebKit2.WebView.new_with_user_content_manager(m); s=v.get_settings(); s.set_enable_write_console_messages_to_stdout(True); s.set_enable_webgl(True); s.set_hardware_acceleration_policy(WebKit2.HardwareAccelerationPolicy.ALWAYS); s.set_media_playback_requires_user_gesture(False)
s.set_user_agent('Mozilla/5.0 (iPhone; CPU iPhone OS 18_6 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/26.0 Mobile/15E148 Safari/604.1')
w.add(v); w.show_all(); v.load_uri(url); t0=time.time(); state={'go':0}
def pid():
    for d in os.listdir('/proc'):
        if d.isdigit():
            try:
                if 'WebKitWebProcess' in open(f'/proc/{d}/cmdline').read(): return d
            except Exception: pass
def rss(p):
    o={}
    for l in open(f'/proc/{p}/smaps_rollup'):
        q=l.split(); 
        if q[0] in('Rss:','Pss:','Anonymous:','Shared_Dirty:','Private_Dirty:'): o[q[0][:-1]]=int(q[1])//1024
    return o
JS=r"""(function(){try{const g=window.GenesisWorld&&GenesisWorld.view,q=window.GenesisUniverse,s=g&&g.state(),m=g&&g.memory();const f=FLOW_();return JSON.stringify({film:q&&q.on?Math.round((q.clock?q.clock():q.s)*10)/10:null,gl:Math.round(sum/1e6),eng:m&&Math.round(m.engine/1e6),wk:m&&m.workers.map(x=>Math.round(x/1e6)).join('+'),alt:s&&Math.round(s.altitude),fr:s&&s.frames,flow:Object.entries(f).filter(([k,v])=>k[0]!='#'&&v>1e6).map(([k,v])=>k+' '+(v/1e6).toFixed(1)).join('; ')})}catch(e){return 'E '+e.message}})()"""
def tick():
    def done(o,r):
        try: j=v.evaluate_javascript_finish(r).to_string()
        except Exception as e: j='X '+str(e)
        p=pid(); print('%ds'%(time.time()-t0),rss(p) if p else None,j[:700],flush=True)
        if not state['go'] and '"eng":' in j and '"eng":null' not in j and time.time()-t0>45:
            state['go']=1; print('GO',flush=True); v.evaluate_javascript(start,-1,None,None,None,None)
    v.evaluate_javascript(JS,-1,None,None,None,done); return True
GLib.timeout_add(4000,tick); GLib.timeout_add(int(secs*1000),Gtk.main_quit)
v.connect('web-process-terminated',lambda *a:print('DEAD',a[1:],flush=True))
Gtk.main()
