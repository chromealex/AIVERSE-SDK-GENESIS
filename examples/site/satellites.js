/* The box "Искусственные спутники", first on the arc of moons: shows or hides the points, orbits and names of spacecraft.
 * The choice belongs to the page, not to a viewer: whatever draws a world reads window.GENESIS_SATELLITES.on and redraws on
 * the event "genesis:satellites" (detail: {on}). Craft still open from the arc and from the list "Аппараты". The choice is
 * kept in this browser; until it is made the points stay away. While one craft is chosen (`alone`, set by explore.js) `on` is
 * false whatever the box says: that craft is looked at, not the cloud round it. explore.js gives the box its place: it goes with the arc and stops at its end.
 */
(()=>{'use strict';
const KEY='genesis-satellites';let kept=null;try{kept=localStorage.getItem(KEY);}catch(e){}
const line=document.createElement('label');line.className='crafts';line.hidden=true;line.innerHTML='<input type="checkbox"><span></span>';
const box=line.firstElementChild,words=()=>{line.lastElementChild.textContent=T('Искусственные спутники');};
let want=kept==='on',alone=false;const say=was=>{if(was!==S.on)dispatchEvent(new CustomEvent('genesis:satellites',{detail:{on:S.on}}));};
const S=window.GENESIS_SATELLITES={line,get on(){return want&&!alone;},set(on){const was=S.on;want=box.checked=!!on;try{localStorage.setItem(KEY,want?'on':'off');}catch(e){}say(was);},
  get alone(){return alone;},set alone(on){if(alone===!!on)return;const was=S.on;alone=!!on;say(was);}};
box.checked=want;box.addEventListener('change',()=>S.set(box.checked));words();if(T.onchange)T.onchange(words);
document.getElementById('dial').append(line);
})();
