// Run from an empty writable capture directory with a fresh Playwright CLI
// session on the staged demo. playwright-cli run-code --filename web_boundary.js
// Mouse and keyboard travel through InputFlow. No camera state is injected.
async page => {
    const timeout=60000, errors=[], frames=[], reference=new Map();
    const onError=e=>errors.push(e.message);
    const onLog=m=>{if(m.type()==="error")errors.push(m.text())};
    const check=(ok,message)=>{if(!ok)throw Error(message)};
    const settle=async d=>page.waitForFunction(target=>{
        const pose=JSON.parse(document.querySelector("canvas").dataset.pose);
        return Math.abs(Math.log(pose[2]/target))<.000002;
    },d,{timeout});
    const read=()=>page.evaluate(()=>{
        const d=document.querySelector("canvas").dataset;
        const [east,south,distance]=JSON.parse(d.pose);
        const [lat,lon,seed]=JSON.parse(d.location);
        return {east,south,distance,lat,lon,seed,strata:d.strata,macro:Number(d.macro),
            faults:JSON.parse(d.strataPages).ground.faults};
    });
    const drag=async(x,y,dx,dy)=>{
        await page.mouse.move(x,y);await page.mouse.down();
        await page.waitForTimeout(100);
        await page.mouse.move(x+dx,y+dy,{steps:10});
        await page.waitForTimeout(100);await page.mouse.up();
        await page.waitForTimeout(200);
    };
    page.on("pageerror",onError);
    page.on("console",onLog);
    try {
        await page.setViewportSize({width:1280,height:720});
        await page.reload({waitUntil:"domcontentloaded",timeout});
        await page.waitForFunction(()=>performance.getEntriesByName("lunar-site-ready").length>0,null,{timeout});
        // Drag from outside the disk so the press does not pick a second site.
        await drag(1210,350,-5,57);
        const target=await read();
        check(Math.abs(target.lat-13.70236)<.16&&Math.abs(target.lon-25.03476)<.16,
            "Unexpected site "+JSON.stringify(target));
        const km=[];
        let last=4200000;
        for(const d of [598500,590000,598500]){
            await page.mouse.wheel(0,625*Math.log(d/last));
            await settle(d);
            await page.waitForFunction(()=>JSON.parse(document.querySelector("canvas").dataset.strataPages).ground?.ready,null,{timeout});
            await page.waitForTimeout(700);
            const pose=await read();
            check(pose.seed===target.seed&&!pose.faults,"Site drift");
            await page.screenshot({path:"boundary-"+km.length+"-"+d+".png",timeout});
            km.push(pose);
            last=d;
        }
        check(!errors.length,errors.join(" | "));
        return km;
    }finally{
        page.off("pageerror",onError);page.off("console",onLog);
    }
}
