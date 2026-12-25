// Run with node web_orbit_check.js. No browser, network or staged assets.
// Independently trace a grid of screen rays through the real tile selector.
const fs=require("node:fs"), assert=require("node:assert/strict");
const html=fs.readFileSync(__dirname+"/web/index.html","utf8").replace(/\r\n/g,"\n");
const code=html.slice(html.indexOf("  const dot=(a,b)=>"),html.indexOf("  Module.orbitView="));
const select=new Function("states","rad",code+"\nreturn prioritize;")(Array(32),Math.PI/180);
const {sin,cos,PI,tan,asin,atan2,sqrt}=Math;
let samples=0;
for(let i=0;i<200;++i){
    const lat=i<2?(i-.5)*PI:sin(i*17.53)*PI/2,lon=i%3?cos(i*31.49)*PI:PI;
    const yaw=i*.765,pitch=.12+1.45*(.5+.5*cos(i*11.06)),fov=.7,aspect=i%2?.55:1.75;
    const sy=sin(yaw),cy=cos(yaw),sp=sin(pitch),cp=cos(pitch);
    const d=i%5===0?2.4:.08+i*.003;
    const x=sy*cp*d,y=sp*d+1,z=cy*cp*d;
    const ids=select(lat,lon,yaw,pitch,fov,aspect,x,y-1,z,1,0);
    const seen=new Set();
    for(let u=-64;u<=64;++u)for(let v=-64;v<=64;++v){
        const a=u/64*tan(fov/2)*aspect,b=v/64*tan(fov/2);
        const dx=cy*a-sy*(cp+sp*b),dy=cp*b-sp,dz=-sy*a-cy*(cp+sp*b);
        const along=-(x*dx+y*dy+z*dz),length2=1+a*a+b*b;
        const disc=along*along-length2*(x*x+y*y+z*z-1);
        if(disc<0||along<=0)continue;
        const t=(along-sqrt(disc))/length2,X=x+t*dx,Y=y+t*dy,Z=z+t*dz;
        const phi=asin(Math.max(-1,Math.min(1,Y*sin(lat)-Z*cos(lat))));
        const lambda=lon+atan2(X,Y*cos(lat)+Z*sin(lat));
        const col=(Math.floor(lambda/(PI/4))+12)%8;
        const row=Math.min(3,Math.floor((PI/2-phi)/(PI/4)));
        const tile=row*8+col;
        assert(ids.includes(tile),"missing tile "+tile+" at pose "+i);
        seen.add(tile);
        ++samples;
    }
    // A tile may be visible only in a thin strip between the sampled rays.
    assert(ids.length-seen.size<=4,"excessive fetches at pose "+i);
}
console.log("200 views, "+samples+" visible rays including poles and antimeridian");

// Exercise the actual streaming queue through its renderer handoff. No
// colour file should be requested, mounted or unlinked in relief mode.
async function checkTransfer(style) {
    const queue=html.slice(html.indexOf("  const states=assets.orbit.map"),html.indexOf("})();\n__MARKER_LAYER__"));
    const files=new Set(),requests=[],canvas={dataset:{}};
    const module={FS:{
        writeFile(path,data){assert.equal(data.length,1); files.add(path)},
        unlink(path){assert(files.delete(path))}
    }};
    const fetch=async path=>{
        requests.push(path);
        return {ok:true,arrayBuffer:async()=>new ArrayBuffer(1)};
    };
    const orbit=Array.from({length:32},()=>({path:"slope",length:1,color:{path:"albedo",length:1}}));
    new Function("assets","Module","canvas","fetch","boot","orbitStyle",queue)(
        {orbit},module,canvas,fetch,{hidden:true},style);
    module.orbitView(0,0,0,1.5,.7,1.75,0,2.4,0,1,0);
    assert.equal(module.orbitTile(),-1);
    await new Promise(resolve=>setImmediate(resolve));
    const id=module.orbitTile();
    assert(id>=0);
    const relief=style==="relief";
    assert(files.has("/orbit.jpg"));
    assert.equal(files.has("/color.jpg"),!relief);
    assert.equal(requests.includes("albedo"),!relief);
    module.orbitTaken(id,true);
    assert.equal(files.size,0);
    assert.deepEqual(JSON.parse(canvas.dataset.orbitTiles).loaded,[id]);
    module.orbitView();
}
Promise.all(["grey","relief","photo"].map(checkTransfer))
    .then(()=>console.log("All three orbital transfer modes passed"))
    .catch(error=>{console.error(error.message);process.exitCode=1});
