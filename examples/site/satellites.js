/* The box "Искусственные спутники", first on the arc of moons: shows or hides the points, orbits and names of spacecraft.
 * The choice belongs to the page, not to a viewer: whatever draws a world reads window.GENESIS_SATELLITES.on and redraws on
 * the event "genesis:satellites" (detail: {on}). Craft still open from the arc and from the list "Аппараты". The choice is
 * kept in this browser. explore.js gives the box its place: it goes with the arc and stops at its end.
 */
(()=>{'use strict';
const KEY='genesis-satellites';let kept=null;try{kept=localStorage.getItem(KEY);}catch(e){}
const line=document.createElement('label');line.className='crafts';line.hidden=true;line.innerHTML='<input type="checkbox"><span></span>';
const box=line.firstElementChild,words=()=>{line.lastElementChild.textContent=T('Искусственные спутники');};
const S=window.GENESIS_SATELLITES={on:kept!=='off',line,set(on){S.on=box.checked=!!on;try{localStorage.setItem(KEY,S.on?'on':'off');}catch(e){}dispatchEvent(new CustomEvent('genesis:satellites',{detail:{on:S.on}}));}};
box.checked=S.on;box.addEventListener('change',()=>S.set(box.checked));words();if(T.onchange)T.onchange(words);
document.getElementById('dial').append(line);
})();
