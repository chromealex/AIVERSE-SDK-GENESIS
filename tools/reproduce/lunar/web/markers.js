// The engine's SelectSurface action owns clicks. This passive overlay
// receives only projection data and the viewport's normalized cursor.
const markerLayer=document.getElementById("markers"), markerList=document.getElementById("markerList");
const sites=__LUNAR_MARKERS__;
const rad=Math.PI/180;
function activity(id){
  const state=sites[id][13]||"unknown";
  return state==="operating" && Date.now()>Date.UTC(2027,0,20)?"unknown":state;
}
let projection=[],pins=[],hoverPin=null,selectedSite=-1;
Module.sites=sites;
Module.hardware=assets.hardware;
Module.startSite=track?-1:sites.findIndex(s=>s[0]===query.get("site"));
Module.siteRange=trackRange>=.02&&trackRange<=4200000?trackRange:40;
const guide=document.getElementById("guide");
const pairs=new Map();
for(const [a,b] of [["Luna17","Lunokhod1"],["Luna21","Lunokhod2"],["ChangE3","Yutu1"]]){
  const i=sites.findIndex(s=>s[0]===a),j=sites.findIndex(s=>s[0]===b);
  if(i<0||j<0)continue;
  const p=sites[i],q=sites[j];
  const distance=3474.8*Math.asin(Math.hypot(Math.sin((p[2]-q[2])*rad/2),
    Math.sqrt(Math.cos(p[2]*rad)*Math.cos(q[2]*rad))*Math.sin((p[3]-q[3])*rad/2)));
  for(const [from,to] of [[i,j],[j,i]])pairs.set(from,{to,label:"↗ "+sites[to][1]+" · "+(distance<1?Math.round(distance*1000)+" m":distance.toFixed(2)+" km")});
}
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
Module.projectSites=(lat,lon,yaw,pitch,fov,ex,ey,ez,radius,distance,units,selected,ready,inSight)=>{
  const w=canvas.clientWidth,h=canvas.clientHeight;
  // Loading an orbital texture can wake a stationary camera. Preserve
  // the existing popup and its active row across these redraws.
  const key=[w,h,lat,lon,yaw,pitch,fov,ex,ey,ez,radius,distance,units,selected,ready,revision];
  if(key.every((v,i)=>v===projection[i]))return;
  // Keep the touch chooser during background model uploads. InputFlow
  // closes it on camera gestures. Resize invalidates the CSS bounds.
  if(touchGroup&&(w!==projection[0]||h!==projection[1]))Module.closePins();
  projection=key;
  Module.updateLro?.();
  const focal=h/(2*Math.tan(fov/2)),sl=Math.sin(lat),cl=Math.cos(lat);
  const sx=Math.sin(yaw),cx=Math.cos(yaw),sy=Math.sin(pitch),cy=Math.cos(pitch);
  pins=[]; hoverPin=null; selectedSite=-1;
  if(!touchGroup)markerList.hidden=true;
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
    if(!visible || (local && !inSight(i)))continue;
    if(target){
      const site=sites[i],range=Math.hypot(dx,dy,dz)/units;
      const label=range>=1000?(range/1000).toFixed(1)+" km":range.toFixed(range<10?2:0)+" m";
      const small=document.createElement("small");
      const kind=site[5];
      const coverage=assets.hardware[kind]?(resident.has(kind)?(kind==="impact"?"3D · impact reconstruction":"3D"):requests.get(kind)?.failed?"retrying":
        requests.has(kind)?"loading 3D":"3D on approach"):
        kind==="impact"?"impact site":"coordinates only";
      small.textContent=label+" · "+coverage;
      const facts=document.createElement("div"),note=document.createElement("div");
      facts.className="facts";note.className="note";
      facts.textContent=site[8]+" · "+site[9]+" · "+site[10];
      note.textContent=site[11];
      guide.replaceChildren((site[4]?"≈ ":"")+site[1],small,facts,note);
      const state=document.createElement("div");
      state.className="status";
      guide.dataset.life=activity(i);
      state.textContent=site[13]==="operating"?(activity(i)==="unknown"?
        "Current status unconfirmed · Last reported active in the 2026 dec 20 review.":
        site[12]+" Stationary · Checked 2026 dec 20"):site[12];
      guide.append(state);
      if(pairs.has(i) && !document.documentElement.classList.contains("walking")){
        const pair=pairs.get(i),row=document.createElement("div");
        row.textContent=pair.label;
        row.dataset.destination=pair.to;
        row.style.cssText="margin-top:4px;padding:7px 0;border-top:1px solid #fff3;color:#ffc275";
        guide.append(row);
      }
      guide.hidden=false;
      guide.dataset.site=site[0];
      guide.dataset.index=i;
      guide.dataset.range=range;
      const gx=u+guide.offsetWidth+20>w?u-guide.offsetWidth-14:u+14,gy=v+12;
      guide.style.left=Math.max(8,Math.min(w-guide.offsetWidth-8,gx))+"px";
      guide.style.top=Math.max(8,Math.min(h-guide.offsetHeight-85,gy))+"px";
    }
    const group=pins.find(p=>Math.hypot(u-p.u,v-p.v)<22);
    if(group)group.ids.push(i);
    else pins.push({u,v,ids:[i]});
  }
  if(touchGroup&&!pins.some(p=>p.ids.length===touchGroup.pin.ids.length&&
      p.ids.every((id,i)=>id===touchGroup.pin.ids[i])))Module.closePins();
  while(markerLayer.children.length>pins.length)markerLayer.lastChild.remove();
  pins.forEach((p,i)=>{
    const dot=markerLayer.children[i]||markerLayer.appendChild(document.createElement("span"));
    const states=[...new Set(p.ids.map(activity))];
    dot.dataset.life=states.length===1?states[0]:"mixed";
    // A group must not conceal the only operational site at this scale.
    dot.style.boxShadow=states.includes("operating")?"0 0 0 2px #57ed98":"";
    dot.style.transform="translate("+p.u+"px,"+p.v+"px)";
    dot.textContent=p.ids.length>1?p.ids.length:"";
    const target=p.ids.includes(selected);
    dot.classList.toggle("target",target && p.ids.length===1);
    dot.dataset.site=sites[target?selected:p.ids[0]][0];
  });
};
let touchGroup=null;
Module.closePins=()=>{
  markerList.hidden=true;
  markerList.classList.remove("chooser");
  hoverPin=null;
  touchGroup=null;
  selectedSite=-1;
};

// No native scrolling on the passive overlay. Cycle through long groups
// with one extra row, keeping every label at least 44 CSS pixels high.
function showGroup(pin,page=0){
  const area=document.querySelector("main"),pad=getComputedStyle(area);
  const x0=parseFloat(pad.paddingLeft),y0=parseFloat(pad.paddingTop);
  const x1=canvas.clientWidth-parseFloat(pad.paddingRight)-52;
  const y1=canvas.clientHeight-parseFloat(pad.paddingBottom)-52;
  const width=Math.min(278,x1-x0),capacity=Math.max(2,Math.floor((y1-y0)/44));
  const size=pin.ids.length>capacity?capacity-1:capacity;
  const pages=Math.ceil(pin.ids.length/size);
  const ids=pin.ids.slice(page*size,(page+1)*size);
  const left=Math.max(x0,Math.min(x1-width,pin.u+(pin.u<canvas.clientWidth/2?20:-width-20)));
  const top=Math.max(y0,Math.min(y1-(ids.length+(pages>1?1:0))*44,pin.v-22));
  markerList.style.cssText="left:"+left+"px;top:"+top+"px;width:"+width+"px";
  markerList.replaceChildren(...ids.map(siteRow));
  if(pages>1){
    const more=document.createElement("div");
    more.className="more";
    more.textContent="More  ·  "+(page+1)+" / "+pages+"  ›";
    markerList.appendChild(more);
  }
  touchGroup={pin,ids,next:(page+1)%pages};
  markerList.classList.add("chooser");
  markerList.hidden=false;
}
function siteRow(id){
  const el=document.createElement("div");
  el.dataset.site=sites[id][0];
  el.dataset.life=activity(id);
  el.textContent=(sites[id][4]?"≈ ":"")+sites[id][1];
  return el;
}
Module.siteAt=(x,y,tap=false)=>{
  Module.pairedTarget=false;
  const w=canvas.clientWidth,h=canvas.clientHeight;
  x*=w/canvas.width;y*=h/canvas.height;
  if(!guide.hidden && !touchGroup){
    const row=guide.querySelector("[data-destination]");
    if(row){
      const r=row.getBoundingClientRect();
      if(x>=r.left && x<r.right && y>=r.top && y<r.bottom){
        Module.pairedTarget=true;
        return Number(row.dataset.destination);
      }
    }
  }
  if(touchGroup){
    if(!tap)return -2;
    const r=markerList.getBoundingClientRect();
    if(x>=r.left&&x<r.right&&y>=r.top&&y<r.bottom){
      const row=Math.floor((y-r.top)/44);
      if(row===touchGroup.ids.length){
        showGroup(touchGroup.pin,touchGroup.next);
        return -2;
      }
      const site=touchGroup.ids[row];
      Module.closePins();
      return site;
    }
    Module.closePins();
  }
  if(tap){
    document.documentElement.classList.add("touch");
    Module.closePins();
    let nearest=null,radius=24;
    for(const p of pins){
      const d=Math.hypot(x-p.u,y-p.v);
      if(d<radius){nearest=p;radius=d;}
    }
    if(nearest){
      if(nearest.ids.length===1)return nearest.ids[0];
      showGroup(nearest);
      return -2;
    }
  }
  if(!guide.hidden){
    const box=guide.getBoundingClientRect();
    if(x>=box.left&&x<box.right&&y>=box.top&&y<box.bottom&&!hoverPin)
      return Number(guide.dataset.index);
  }
  if(tap)return -1;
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
      markerList.replaceChildren(...pin.ids.map(siteRow));
    }
  }
  selectedSite=pin?pin.ids[0]:-1;
  return selectedSite;
};

// Geocentric-style Cartesian interpolation in the Moon-fixed frame avoids
// both longitude wrapping and the singularity at the poles.
function lroPosition(feed, seconds){
  const t=(seconds-feed.start)/60, n=feed.lro.length;
  if(t<0||t>n-1+.5)return null;
  const i=Math.min(n-2,Math.floor(t)), f=t-i;
  function point(index){
    const [lon,lat,r]=feed.lro[index],p=lat*Math.PI/180,l=lon*Math.PI/180;
    return [r*Math.cos(p)*Math.cos(l),r*Math.cos(p)*Math.sin(l),r*Math.sin(p)];
  }
  const a=point(i),b=point(i+1),prev=point(Math.max(0,i-1));
  return a.map((v,k)=>v+f*(b[k]-v)+(i?f*(f-1)*.5*(prev[k]-2*v+b[k]):0));
}
function projectLro(point,view){
  const [lat,lon,yaw,pitch,fov,ex,ey,ez,radius,distance]=view;
  if(distance<270000)return null;
  const [a,b,c]=point,scale=radius/1737.4;
  const along=a*Math.cos(lon)+b*Math.sin(lon);
  const x=(b*Math.cos(lon)-a*Math.sin(lon))*scale-ex;
  const y=(Math.cos(lat)*along+Math.sin(lat)*c)*scale-radius-ey;
  const z=(Math.sin(lat)*along-Math.cos(lat)*c)*scale-ez;
  const t=Math.max(0,Math.min(1,-(x*ex+y*(ey+radius)+z*ez)/(x*x+y*y+z*z)));
  if(Math.hypot(ex+t*x,ey+radius+t*y,ez+t*z)<radius)return null;
  const forward=Math.sin(yaw)*x+Math.cos(yaw)*z;
  const depth=-Math.cos(pitch)*forward-Math.sin(pitch)*y;
  if(depth<=0)return null;
  const focal=canvas.clientHeight/(2*Math.tan(fov/2)*depth);
  return [canvas.clientWidth/2+focal*(Math.cos(yaw)*x-Math.sin(yaw)*z),
    canvas.clientHeight/2+focal*(Math.sin(pitch)*forward-Math.cos(pitch)*y)];
}
function followLro(){
  const tag=document.getElementById("lro");
  const action=document.getElementById("inspectLro"), info=document.getElementById("orbitInfo");
  let feed,tracking=false;
  Module.startLro=query.get("site")==="LRO";
  Module.hitLro=(x,y)=>{
    x*=canvas.clientWidth/canvas.width;y*=canvas.clientHeight/canvas.height;
    const hit=(node,pad)=>{
      const r=node.getBoundingClientRect();
      return r.width&&x>=r.left-pad&&x<=r.right+pad&&y>=r.top-pad&&y<=r.bottom+pad;
    };
    return hit(action,0)||(!tag.hidden&&(hit(tag.firstElementChild,12)||hit(tag.lastElementChild,8)));
  };
  Module.showLro=active=>{
    tracking=active;
    Module.closePins();
    document.body.classList.toggle("tracking",active);
    info.hidden=!active;
    action.textContent=active?"← Back to Moon":"LRO · 3D";
    update();
  };
  async function refresh(){
    for(const url of ["https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/gh-pages/lro.json","lro.json"]){
      try{
        const response=await fetch(url,{cache:"no-cache"});
        if(!response.ok)continue;
        const data=await response.json();
        if(!Number.isInteger(data.start)||data.lro?.length!==4381||
          !data.lro.every(p=>Array.isArray(p)&&p.length===3&&p.every(Number.isFinite)&&
            Math.abs(p[0])<=360&&Math.abs(p[1])<=90&&p[2]>1737.4&&p[2]<2300))continue;
        if(!feed||data.start>feed.start)feed=data;
        if(lroPosition(feed,Date.now()/1000))break;
      }catch{} // Offline visits can use the bundled snapshot until it expires.
    }
  }
  function update(){
    if(document.hidden)return;
    const now=Date.now()/1000,view=projection.slice(2);
    const pos=feed&&lroPosition(feed,now);
    const prior=pos&&lroPosition(feed,now-1);
    const radius=pos?Math.hypot(...pos):0;
    Module.lroRadius=radius;
    if(pos){
      Module.lroLat=Math.asin(pos[2]/radius);
      Module.lroLon=Math.atan2(pos[1],pos[0]);
    }
    const label=pos?Math.round(radius-1737.4)+" km altitude · "+
      (prior?Math.hypot(...pos.map((v,i)=>v-prior[i])).toFixed(2)+" km/s · ":"")+
      (now>feed.start+60*(feed.lro.length-1)?"extrapolated":"JPL estimate"):"Orbit estimate unavailable";
    if(tracking){
      tag.hidden=true;
      info.querySelector("output").textContent=Module.lroLoaded?label:
        requests.get("lro")?.failed?"Retrying 3D model…":"Loading 3D model…";
      return;
    }
    const xy=pos&&view.length&&projectLro(pos,view);
    tag.hidden=!xy||xy[0]<0||xy[1]<0||xy[0]>canvas.clientWidth||xy[1]>canvas.clientHeight;
    if(tag.hidden)return;

    const old=prior&&projectLro(prior,view);
    tag.style.transform="translate("+xy[0]+"px,"+xy[1]+"px)";
    tag.firstElementChild.hidden=!old;
    if(old)tag.firstElementChild.style.transform="rotate("+Math.atan2(xy[1]-old[1],xy[0]-old[0])+"rad)";
    tag.lastElementChild.textContent="LRO · 3D · "+label;
  }
  refresh();
  setInterval(refresh,3600000);
  Module.updateLro=update;
  setInterval(update,100);
}
if(typeof window!=="undefined"&&document.getElementById("lro"))followLro();
