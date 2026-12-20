// node web_touch_check.cjs <served lunar URL> [capture prefix]
const {chromium}=require("playwright");
const assert=require("node:assert/strict");
(async()=>{
    const browser=await chromium.launch({channel:"chrome",args:["--use-angle=metal"]});
    try {
        const page=await browser.newPage({viewport:{width:390,height:844},isMobile:true,hasTouch:true,deviceScaleFactor:2});
        const errors=[];
        page.on("pageerror",e=>errors.push(e.message));
        const cdp=await page.context().newCDPSession(page);
        const point=(x,y,id=1)=>({x,y,id});
        const send=(type,...touchPoints)=>cdp.send("Input.dispatchTouchEvent",{type,touchPoints});
        const drag=async(a,b)=>{
            await send("touchStart",...a);
            for(let i=1;i<=8;i++){
                await send("touchMove",...a.map(({x,y,id},k)=>point(x+(b[k].x-x)*i/8,y+(b[k].y-y)*i/8,id)));
                await page.waitForTimeout(45);
            }
            await send("touchEnd");
            await page.waitForTimeout(500);
        };
        const pos=async selector=>{
            const b=await page.locator(selector).first().boundingBox();
            assert(b,selector);
            return point(b.x+b.width/2,b.y+b.height/2);
        };
        const tap=async selector=>{
            const {x,y}=await pos(selector);
            await page.touchscreen.tap(x,y);
            await page.waitForTimeout(400);
        };
        const state=()=>page.evaluate(()=>{
            const d=document.querySelector("canvas").dataset;
            return {backend:d.backend,location:JSON.parse(d.location),pose:JSON.parse(d.pose),
                pitch:Number(d.tiltPitch),clock:document.querySelector("#clock").textContent};
        });
        const capture=async name=>{
            if(process.argv[3])await page.screenshot({path:process.argv[3]+name+".png",scale:"css"});
        };
        await page.goto(process.argv[2]);
        await page.waitForFunction(()=>window.Module?.surfaceReady&&document.querySelector("#markers span"));
        await capture("orbit");
        const before=await state();
        await drag([point(170,340)],[point(245,395)]);
        const rotated=await state();
        console.log("rotate",before,rotated);
        assert.notDeepEqual(rotated.location,before.location);
        await drag([point(145,380),point(245,380,2)],[point(75,380),point(315,380,2)]);
        const zoom=await state();
        console.log("pinch",zoom);
        assert(zoom.pose[2]<.65*rotated.pose[2]);
        await tap('[data-tool="4"]');
        await page.waitForFunction(()=>JSON.parse(document.querySelector("canvas").dataset.pose)[2]>4199900);
        const group="#markers span:not(:empty)";
        await page.waitForSelector(group);
        await tap(group);
        await capture("group");
        await tap("#markerList div");
        assert(await page.locator("#guide").isVisible());
        await tap('[data-tool="3"]');
        await page.waitForFunction(()=>Math.abs(JSON.parse(document.querySelector("canvas").dataset.pose)[2]-16)<.1);
        const ground=await state();
        await drag([point(120,390),point(225,390,2)],[point(180,390),point(285,390,2)]);
        const pan=await state();
        console.log("pan",ground,pan);
        assert.notDeepEqual(pan.pose.slice(0,2),ground.pose.slice(0,2));
        assert(Math.abs(pan.pose[2]-16)<.1);
        await tap('[data-tool="6"]');
        assert.notEqual((await state()).clock,pan.clock);
        await tap('[data-tool="7"]');
        assert.equal((await state()).clock,pan.clock);
        await send("touchStart",await pos('[data-tool="1"]'));
        await page.waitForTimeout(550);
        await send("touchCancel");
        await page.waitForTimeout(1400);
        const stopped=await state();
        assert(stopped.pose[2]<15);
        await page.waitForTimeout(500);
        assert(Math.abs((await state()).pose[2]-stopped.pose[2])<.03);
        const plus=await pos('[data-tool="1"]');
        await send("touchStart",plus);
        await page.waitForSelector('[data-tool="1"].held');
        await send("touchMove",point(plus.x-100,plus.y));
        await page.waitForSelector('[data-tool="1"].held',{state:"detached"});
        await page.waitForTimeout(1200);
        const slipped=await state();
        await page.waitForTimeout(400);
        assert(Math.abs((await state()).pose[2]-slipped.pose[2])<.03);
        await send("touchEnd");
        await page.setViewportSize({width:844,height:390});
        await page.waitForTimeout(800);
        await capture("landscape");
        await tap('[data-tool="2"]');
        assert((await state()).pose[2]>slipped.pose[2]);
        assert.deepEqual(errors,[]);
        console.log("PASS",before.backend);
    } finally {await browser.close()}
})().catch(err=>{console.error(err.message);process.exitCode=1});
