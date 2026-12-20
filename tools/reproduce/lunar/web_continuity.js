// Run from an empty writable capture directory with a fresh Playwright CLI
// session on the staged demo. playwright-cli run-code --filename web_continuity.js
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
        await page.keyboard.press("7",{delay:140});
        await settle(4);
        await drag(640,420,0,-94);
        await page.waitForFunction(()=>{
            const d=document.querySelector("canvas").dataset;
            const p=JSON.parse(d.strataPages).ground;
            return p.ready&&!p.pending&&d.strata!=="OFF";
        },null,{timeout});
        const stops=[4,3.5,3,2.5,2.01,1.99,1.6,1.22,1.2,1.1,1.05,1.01,.987,.92,.82];
        let last=4;
        for(const direction of ["in","out"]){
            for(const d of direction==="in"?stops:stops.slice(0,-1).reverse()){
                if(last!==d)await page.mouse.wheel(0,625*Math.log(d/last));
                await settle(d);
                // Allow TAA history to settle at the same physical stop.
                await page.waitForTimeout(250);
                const pose=await read();
                const name=direction+"-"+String(Math.round(1000*d)).padStart(4,"0")+"mm";
                check(pose.seed===target.seed&&!pose.east&&!pose.south&&!pose.faults,name+" site drift or page fault");
                if(direction==="in")reference.set(d,pose);
                else check(Math.abs(reference.get(d).distance-pose.distance)<.00001
                    &&reference.get(d).macro===pose.macro,name+" reverse zoom mismatch");
                await page.screenshot({path:name+".png",timeout});
                frames.push({name,...pose});
                last=d;
            }
        }
        check(!errors.length,errors.join(" | "));
        return {target,frames,errors};
    }finally{
        page.off("pageerror",onError);page.off("console",onLog);
    }
}
