// The engine's SelectSurface action owns clicks. This passive overlay
// receives only projection data and the viewport's normalized cursor.
const markerLayer=document.getElementById("markers"), markerList=document.getElementById("markerList");
const sites=__LUNAR_MARKERS__;
const rad=Math.PI/180;
let projection=[],pins=[],hoverPin=null,selectedSite=-1;
Module.sites=sites;
Module.projectSites=(lat,lon,yaw,pitch,fov,ex,ey,ez,radius,distance)=>{
  const w=canvas.clientWidth,h=canvas.clientHeight;
  // Loading an orbital texture can wake a stationary camera. Preserve
  // the existing popup and its active row across these redraws.
  const key=[w,h,lat,lon,yaw,pitch,fov,ex,ey,ez,radius,distance];
  if(key.every((v,i)=>v===projection[i]))return;
  projection=key;
  const focal=h/(2*Math.tan(fov/2)),sl=Math.sin(lat),cl=Math.cos(lat);
  const sx=Math.sin(yaw),cx=Math.cos(yaw),sy=Math.sin(pitch),cy=Math.cos(pitch);
  pins=[]; hoverPin=null; selectedSite=-1;
  markerList.hidden=true;
  if(distance>=235000)for(let i=0;i<sites.length;++i){
    const phi=sites[i][2]*rad,dl=sites[i][3]*rad-lon;
    const north=Math.sin(phi),along=Math.cos(phi)*Math.cos(dl);
    const x=Math.cos(phi)*Math.sin(dl),y=cl*along+sl*north,z=sl*along-cl*north;
    // A tangent plane separates visible points from the hidden hemisphere.
    if(x*ex+y*(ey+radius)+z*ez<=radius)continue;
    const dx=x*radius-ex,dy=(y-1)*radius-ey,dz=z*radius-ez;
    const alongView=sx*dx+cx*dz,depth=-cy*alongView-sy*dy;
    if(depth<=0)continue;
    const u=w/2+focal*(cx*dx-sx*dz)/depth,v=h/2-focal*(cy*dy-sy*alongView)/depth;
    if(u<9||v<9||u>w-9||v>h-9)continue;
    const group=pins.find(p=>Math.hypot(u-p.u,v-p.v)<22);
    if(group)group.ids.push(i);
    else pins.push({u,v,ids:[i]});
  }
  while(markerLayer.children.length>pins.length)markerLayer.lastChild.remove();
  pins.forEach((p,i)=>{
    const dot=markerLayer.children[i]||markerLayer.appendChild(document.createElement("span"));
    dot.style.transform="translate("+p.u+"px,"+p.v+"px)";
    dot.textContent=p.ids.length>1?p.ids.length:"";
    dot.dataset.site=sites[p.ids[0]][0];
  });
};
Module.siteAt=(x,y)=>{
  const w=canvas.clientWidth,h=canvas.clientHeight;
  x*=w/canvas.width;y*=h/canvas.height;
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
