// The native InputFlow action owns mode and mute. Only resume a blocked
// audio device here, synchronously within a browser activation gesture.
let soundEnabled=true,helmetActive=false,air=null;
function unlockAir(){
  if(air?.ctx.state==="suspended" && helmetActive && soundEnabled)
    air.ctx.resume().catch(()=>{});
}
for(const type of ["pointerup","keydown","touchend"])
  document.addEventListener(type,unlockAir,{passive:true});
function updateAir(){
  const wanted=helmetActive && soundEnabled && !document.hidden;
  if(!wanted){
    if(air){
      clearInterval(air.timer);
      air.source.stop();
      air.ctx.close().catch(()=>{});
      air=null;
    }
    return;
  }
  if(air)return;
  const Audio=window.AudioContext||window.webkitAudioContext;
  if(!Audio)return;
  const ctx=new Audio(),source=ctx.createBufferSource(),level=ctx.createGain();
  const noise=ctx.createBuffer(1,ctx.sampleRate*3,ctx.sampleRate);
  const channel=noise.getChannelData(0);
  for(let i=0;i<channel.length;i++)channel[i]=Math.random()*2-1;
  source.buffer=noise;
  source.loop=true;
  // The throat, mouth and nasal passages resonate independently.
  const bands=[[4,.83],[3,.54],[2.5,.19]].map(([q,weight])=>{
    const f=ctx.createBiquadFilter(),gain=ctx.createGain();
    f.type="bandpass";f.Q.value=q;gain.gain.value=weight;
    source.connect(f).connect(gain).connect(level);
    return f.frequency;
  });
  level.gain.value=0;
  level.connect(ctx.destination);
  source.start();
  let phase=0,last=ctx.currentTime,effort=0,rate=1;
  function tick(){
    const now=ctx.currentTime,dt=Math.min(.2,now-last);
    last=now;
    const [, ,lift,stride]=JSON.parse(canvas.dataset.eva||"[0,0,0,0]");
    const load=Math.min(1,stride+lift);
    effort+=(load-effort)*dt*(load>effort?.95:.23);
    phase+=dt*(.218+.206*effort)*rate;
    if(phase>=1){phase--;rate=.93+Math.random()*.14;}
    const inhale=phase<.38;
    const t=Math.min(1,inhale?phase/.32:(phase-.38)/.46);
    const wave=Math.min(1,t*(inhale?8:16),(1-t)*5)*Math.exp(-t*(inhale?.5:1.55));
    const pitch=inhale?[440+160*t,1230+350*t,2450]:[475-160*t,1040-260*t,2030];
    bands.forEach((f,i)=>f.setTargetAtTime(pitch[i]*(1+.08*effort),now,.042));
    level.gain.setTargetAtTime((inhale?.24:.32)*(1+.45*effort)*wave*(.94+.12*Math.random()),now,.028);
    document.querySelector("#visor").style.setProperty("--mist",String(.014+.035*(inhale?0:wave)));
  }
  air={ctx,source,timer:setInterval(tick,55)};
  unlockAir();
}
document.addEventListener("visibilitychange",updateAir);
window.addEventListener("pagehide",()=>{helmetActive=false;updateAir()});
Module.toggleBreathing=()=>{
  soundEnabled=!soundEnabled;
  const control=document.querySelector('#eva [data-tool="10"]');
  control.textContent=soundEnabled?"Sound on":"Sound off";
  control.setAttribute("aria-pressed",String(soundEnabled));
  updateAir();
};
