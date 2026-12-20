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
  const ctx=new Audio(),source=ctx.createBufferSource(),filter=ctx.createBiquadFilter(),level=ctx.createGain();
  const noise=ctx.createBuffer(1,ctx.sampleRate*3,ctx.sampleRate);
  const channel=noise.getChannelData(0);
  for(let i=0;i<channel.length;i++)channel[i]=Math.random()*2-1;
  source.buffer=noise;
  source.loop=true;
  filter.type="bandpass";
  filter.Q.value=.74;
  level.gain.value=0;
  source.connect(filter).connect(level).connect(ctx.destination);
  source.start();
  let phase=0,last=ctx.currentTime,effort=0;
  function tick(){
    const now=ctx.currentTime,dt=Math.min(.2,now-last);
    last=now;
    const [, ,lift,stride]=JSON.parse(canvas.dataset.eva||"[0,0,0,0]");
    effort+=(Math.min(1,stride+lift)-effort)*dt*.95;
    phase=(phase+dt*(.20+.22*effort))%1;
    const inhale=phase<.42;
    const wave=Math.sin(Math.PI*(inhale?phase/.42:Math.min(1,(phase-.42)/.51)));
    filter.frequency.setTargetAtTime((inhale?690:360)+wave*190,now,.08);
    level.gain.setTargetAtTime((inhale?.125:.095)*(1+.45*effort)*wave*wave,now,.055);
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
