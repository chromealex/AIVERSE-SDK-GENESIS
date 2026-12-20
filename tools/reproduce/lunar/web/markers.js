// The engine's SelectSurface action owns clicks. This passive overlay
// receives only projection data and the viewport's normalized cursor.
const markerLayer=document.getElementById("markers"), markerList=document.getElementById("markerList");
const sites=__LUNAR_MARKERS__;
const rad=Math.PI/180;
let projection=[],pins=[],hoverPin=null,selectedSite=-1;
Module.sites=sites;
Module.hardware=assets.hardware;
Module.startSite=track?-1:sites.findIndex(s=>s[0]===query.get("site"));
Module.siteRange=trackRange>=.02&&trackRange<=4200000?trackRange:40;
const guide=document.getElementById("guide");
const requests=new Map(),resident=new Set();
let revision=0;
function inventory(){
  canvas.dataset.hardware=JSON.stringify([...resident]);
  ++revision;
}
Module.failedCraft=key=>{
  resident.delete(key);
  inventory();
  const ticket={failed:true};
  requests.set(key,ticket);
  setTimeout(()=>{
    if(requests.get(key)===ticket){requests.delete(key);Module.craftWake=true;}
  },5000);
};
Module.consumeCraft=key=>{
  Module.FS.unlink("/craft/"+key+".glb");
  requests.delete(key);
  resident.add(key);
  inventory();
};
Module.requireCraft=(key,wanted)=>{
  const ticket=requests.get(key);
  if(!wanted){
    if(ticket?.ready)Module.FS.unlink("/craft/"+key+".glb");
    ticket?.controller?.abort();
    requests.delete(key);
    if(resident.delete(key))inventory();
    return 0;
  }
  if(ticket)return ticket.ready?1:0;
  const item=assets.hardware[key],job={controller:new AbortController()};
  requests.set(key,job);
  fetch(item.path,{integrity:item.integrity,cache:"force-cache",signal:job.controller.signal}).then(async r=>{
    if(!r.ok)throw Error("HTTP "+r.status);
    const data=await new Response(r.body.pipeThrough(new DecompressionStream("gzip"))).arrayBuffer();
    if(requests.get(key)!==job)return;
    if(data.byteLength!==item.length)throw Error("Incomplete spacecraft");
    Module.FS.writeFile("/craft/"+key+".glb",new Uint8Array(data),{canOwn:true});
    job.ready=true;
    Module.craftWake=true;
  }).catch(()=>{
    if(requests.get(key)===job)Module.failedCraft(key);
  });
  return 0;
};
inventory();
Module.projectSites=(lat,lon,yaw,pitch,fov,ex,ey,ez,radius,distance,units,selected,ready)=>{
  const w=canvas.clientWidth,h=canvas.clientHeight;
  // Loading an orbital texture can wake a stationary camera. Preserve
  // the existing popup and its active row across these redraws.
  const key=[w,h,lat,lon,yaw,pitch,fov,ex,ey,ez,radius,distance,units,selected,ready,revision];
  if(key.every((v,i)=>v===projection[i]))return;
  projection=key;
  const focal=h/(2*Math.tan(fov/2)),sl=Math.sin(lat),cl=Math.cos(lat);
  const sx=Math.sin(yaw),cx=Math.cos(yaw),sy=Math.sin(pitch),cy=Math.cos(pitch);
  pins=[]; hoverPin=null; selectedSite=-1;
  markerList.hidden=true;
  guide.hidden=true;
  guide.dataset.site="";
  for(let i=0;i<sites.length;++i){
    const phi=sites[i][2]*rad,dl=sites[i][3]*rad-lon;
    const north=Math.sin(phi),along=Math.cos(phi)*Math.cos(dl);
    const x=Math.cos(phi)*Math.sin(dl),y=cl*along+sl*north,z=sl*along-cl*north;
    // A tangent plane separates visible points from the hidden hemisphere.
    const local=distance<270000&&ready;
    const target=i===selected;
    const altitude=sites[i][7];
    if(local ? altitude==null||altitude<=-3000000 : x*ex+y*(ey+radius)+z*ez<=radius)continue;
    const R=local?1737400*units:radius;
    const dx=x*R-ex,dy=(local?altitude*units:(y-1)*R)-ey,dz=z*R-ez;
    const alongView=sx*dx+cx*dz,depth=-cy*alongView-sy*dy;
    const right=cx*dx-sx*dz,down=sy*alongView-cy*dy;
    const u=w/2+focal*right/Math.max(depth,1e-10),v=h/2+focal*down/Math.max(depth,1e-10);
    const visible=depth>0&&u>=9&&v>=9&&u<=w-9&&v<=h-9;
    if(target){
      const site=sites[i],range=Math.hypot(dx,dy,dz)/units;
      const label=range>=1000?(range/1000).toFixed(1)+" км":range.toFixed(range<10?2:0)+" м";
      const small=document.createElement("small");
      const kind=site[5];
      const coverage=assets.hardware[kind]?(resident.has(kind)?"3D":requests.get(kind)?.failed?"повтор загрузки":
        requests.has(kind)?"загрузка 3D":"модель при подлёте"):
        kind==="impact"?"место падения":"только координаты";
      small.textContent=label+" · "+coverage;
      const angle=Math.atan2(down,right);
      const arrow=visible?"":("→↘↓↙←↖↑↗"[(Math.round(angle*4/Math.PI)+8)%8]+" ");
      guide.replaceChildren(arrow+(site[4]?"≈ ":"")+site[1],small);
      guide.hidden=false;
      guide.dataset.site=site[0];
      guide.dataset.index=i;
      guide.dataset.range=range;
      const gx=visible?u+14:w/2+Math.cos(angle)*w/2;
      const gy=visible?v+12:h/2+Math.sin(angle)*h/2;
      guide.style.left=Math.max(8,Math.min(w-guide.offsetWidth-8,gx))+"px";
      guide.style.top=Math.max(8,Math.min(h-guide.offsetHeight-85,gy))+"px";
    }
    if(!visible)continue;
    const group=pins.find(p=>Math.hypot(u-p.u,v-p.v)<22);
    if(group)group.ids.push(i);
    else pins.push({u,v,ids:[i]});
  }
  while(markerLayer.children.length>pins.length)markerLayer.lastChild.remove();
  pins.forEach((p,i)=>{
    const dot=markerLayer.children[i]||markerLayer.appendChild(document.createElement("span"));
    dot.style.transform="translate("+p.u+"px,"+p.v+"px)";
    dot.textContent=p.ids.length>1?p.ids.length:"";
    const target=p.ids.includes(selected);
    dot.classList.toggle("target",target && p.ids.length===1);
    dot.dataset.site=sites[target?selected:p.ids[0]][0];
  });
};
Module.siteAt=(x,y)=>{
  const w=canvas.clientWidth,h=canvas.clientHeight;
  x*=w/canvas.width;y*=h/canvas.height;
  if(!guide.hidden){
    const box=guide.getBoundingClientRect();
    if(x>=box.left&&x<box.right&&y>=box.top&&y<box.bottom&&!hoverPin)
      return Number(guide.dataset.index);
  }
  if(hoverPin){
    const p=hoverPin;
    const row=Math.floor((y-p.top)/22);
    if(x>=p.left&&x<p.left+p.width&&row>=0&&row<p.ids.length){
      const site=p.ids[row];
      if(selectedSite!==site){
        Array.from(markerList.children).forEach((el,i)=>el.classList.toggle("active",row===i));
        selectedSite=site;
      }
      return site;
    }
  }
  const pin=pins.find(p=>Math.hypot(x-p.u,y-p.v)<12);
  if(pin && pin.ids.length===1 && !guide.hidden && pin.ids[0]===Number(guide.dataset.index)){
    markerList.hidden=true;
    hoverPin=null;
    return pin.ids[0];
  }
  if(pin!==hoverPin){
    markerList.hidden=!pin;hoverPin=pin;
    if(pin){
      pin.width=Math.min(250,w-12);
      pin.left=Math.max(6,Math.min(w-pin.width-6,pin.u+(pin.u<w/2?8:-pin.width-8)));
      pin.top=Math.max(6,Math.min(h-pin.ids.length*22-6,pin.v-11));
      markerList.style.cssText="left:"+pin.left+"px;top:"+pin.top+"px;width:"+pin.width+"px";
      markerList.replaceChildren(...pin.ids.map(id=>{
        const el=document.createElement("div");
        el.textContent=(sites[id][4]?"≈ ":"")+sites[id][1];
        return el;
      }));
    }
  }
  selectedSite=pin?pin.ids[0]:-1;
  return selectedSite;
};
