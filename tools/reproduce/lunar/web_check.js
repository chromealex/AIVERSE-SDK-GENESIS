// Run from a writable capture directory after opening the demo with Playwright CLI.
// playwright-cli run-code --filename "$SDK/tools/reproduce/lunar/web_check.js"
// This reloads the open URL. Browser input drives every camera change.
async page => {
    const errors = [], frames = [];
    const onError = e => errors.push(e.message);
    const onLog = m => { if (m.type() === "error") errors.push(m.text()); };
    const check = (ok, message) => { if (!ok) throw Error(message); };
    const timeout = 60000;
    const state = () => page.evaluate(() => {
        const d = document.querySelector("canvas").dataset;
        const [east, south, distance] = JSON.parse(d.pose);
        const [lat, lon, seed] = JSON.parse(d.location);
        const tiles=JSON.parse(d.orbitTiles || "{}");
        const track=d.track, trackVertices=Number(d.trackVertices);
        const pages = JSON.parse(d.strataPages || "{}")[Number(d.orbitWeight) >= 1 ? "globe" : "ground"];
        const eyeHeight=Number(d.eyeHeight), eye=JSON.parse(d.eye);
        const range=document.querySelector("#range").textContent;
        const sunlight=JSON.parse(d.sunDirection), lamps=Number(d.lamps), daylight=Number(d.daylight);
        const shadowTexel=Number(d.shadowTexel), fixed=Number(d.moonCentred);
        return {east, south, distance, eyeHeight, eye, range, focusWeight:Number(d.focusWeight), tiltPitch:Number(d.tiltPitch), tiles, track, trackVertices, sunlight, lamps, daylight, shadowTexel, fixed, lat, lon, seed, strata:d.strata, macro:Number(d.macro), pages};
    });
    const capture = async (name, macro) => {
        await page.waitForFunction(() => {
            const d = document.querySelector("canvas").dataset;
            const source = Number(d.orbitWeight) >= 1 ? "globe" : "ground";
            const p = JSON.parse(d.strataPages || "{}")[source];
            // Macro inspection uses the original ground triangles.
            if(Number(d.macro)>0)return p?.faults || JSON.parse(d.lens||"[]")[1]===1;
            return p?.faults || (p?.ready && !p.pending && d.strata && d.strata !== "OFF");
        }, null, {timeout});
        const pose = await state();
        check(pose.pages && !pose.pages.faults && pose.pages.activeBytes <= pose.pages.budgetBytes,
            name+" failed STRATA residency");
        check(pose.eyeHeight>=.01999 && pose.range.includes("↕") && pose.range.includes("↔"),
            name+" missing height or radius");
        const u=Math.max(0,Math.min(1,Math.log(pose.eyeHeight/.035)/Math.log(4/.035)));
        const expectedLens=pose.macro ? 1-u*u*(3-2*u) : 0;
        check(Math.abs(pose.focusWeight-expectedLens)<1e-5, name+" lens must follow clearance");
        check(macro == null || pose.macro === macro, name+" unexpected MACRO "+pose.macro);
        await page.screenshot({path:name+".png", timeout});
        frames.push({name, ...pose});
        return pose;
    };
    const settle = async metres => {
        await page.waitForFunction(target => {
            const d = JSON.parse(document.querySelector("canvas").dataset.pose)[2];
            return Math.abs(Math.log(d / target)) < .00002;
        }, metres, {timeout});
        await page.waitForTimeout(400);
    };
    const wheel = async metres => {
        const delta = 625 * Math.log(metres / (await state()).distance);
        // Keep individual scrolls below InputFlow's per-update zoom limit.
        const count = Math.ceil(Math.abs(delta) / 2410);
        for (let i=0; i<count; ++i) {
            await page.mouse.wheel(0, delta / count);
            await page.waitForTimeout(500);
        }
        await settle(metres);
    };
    page.on("pageerror", onError);
    page.on("console", onLog);
    try {
        await page.setViewportSize({width:1280, height:720});
        await page.reload({waitUntil:"domcontentloaded", timeout});
        await page.waitForFunction(() => performance.getEntriesByName("lunar-site-ready").length > 0,
            null, {timeout});
        const timing = await page.evaluate(() => Object.fromEntries(
            performance.getEntriesByType("mark").filter(e => e.name.startsWith("lunar-"))
                .map(e => [e.name, Math.round(e.startTime)])));
        const route = await page.evaluate(()=>Module.track&&{
            name:new URLSearchParams(location.search).get("track"),...Module.track,range:Module.trackRange
        });
        if(route){
            await settle(route.range);
            // Even a fully compacted sole must retain its fine powder bed.
            const view=await capture("track-"+route.name,route.range===.02 ? 3 : undefined);
            check(view.track===route.name && view.trackVertices>0 && Math.abs(view.lat-route.lat)<1e-7 &&
                Math.abs(view.lon-route.lon)<1e-7, "track did not load at bookmark");
            check(!errors.length, "track browser errors: "+errors.join(" | "));
            return {timing,frames,errors};
        }
        // Start on the default disk with ?check=clock. Exercise both
        // frames, leaving the observer and the camera controls untouched.
        if (await page.evaluate(()=>new URLSearchParams(location.search).get("check")==="clock")) {
            await settle(4200000);
            const cursor=await page.evaluate(()=>getComputedStyle(document.querySelector("canvas")).cursor);
            check(cursor.includes("crosshair"),"missing viewport crosshair");
            const minute=()=>page.evaluate(()=>Number(document.querySelector("canvas").dataset.solarMinutes));
            const initial=await minute();
            const scrub=async (key,delta)=>{
                await page.keyboard.down(key);
                try {
                    await page.waitForFunction(([start,sign])=>{
                        const t=Number(document.querySelector("canvas").dataset.solarMinutes);
                        return sign*((t-start+2160)%1440-720)>60;
                    },[initial,delta],{timeout});
                } finally { await page.keyboard.up(key); }
            };
            for(const d of [4200000,40]) {
                if(d===40) {
                    await page.mouse.move(640,360);
                    await wheel(d);
                }
                const start=await state();
                for(const [key,sign] of [["KeyJ",-1],["KeyL",1]]) {
                    await scrub(key,sign);
                    const changed=await state();
                    check(Math.abs(changed.distance-start.distance)<.01 &&
                        changed.eye.every((x,i)=>Math.abs(x-start.eye[i])<.001),"time moved the camera");
                    check(Math.hypot(...changed.sunlight.map((x,i)=>x-start.sunlight[i]))>.2,"Sun did not move");
                    frames.push({key,d,hour:await minute(),...changed});
                    await page.keyboard.press("KeyK",{delay:120});
                    await page.waitForFunction(t=>Number(document.querySelector("canvas").dataset.solarMinutes)===t,
                        initial,{timeout});
                    const reset=await state();
                    check(reset.sunlight.every((x,i)=>Math.abs(x-start.sunlight[i])<1e-5),"solar reset failed");
                }
            }
            check(!errors.length,"clock browser errors: "+errors.join(" | "));
            return {timing,frames,errors};
        }
        // Optional night regression. Open the unmodified demo with ?check=beam.
        if (await page.evaluate(()=>new URLSearchParams(location.search).get("check")==="beam")) {
            await settle(4200000);
            await page.mouse.move(1210,350);
            await page.waitForTimeout(300);
            await page.mouse.down();
            await page.waitForTimeout(300);
            await page.mouse.move(910,350,{steps:10});
            await page.waitForTimeout(300);
            await page.mouse.up();
            await page.mouse.move(640,360);
            await page.waitForTimeout(300);
            const night=await state();
            check(!night.daylight && night.lon>100 && !night.lamps,"missed night hemisphere");
            const rendered=()=>page.evaluate(()=>JSON.parse(document.querySelector("canvas").dataset.renderStats).rendered);
            for (const d of [100000,40,.02]) {
                await page.mouse.move(640,360);
                await wheel(d);
                for (const [x,y] of [[640,360],[350,235],[930,485]]) {
                    const before=await rendered();
                    await page.mouse.move(x,y);
                    await page.waitForTimeout(300);
                    await page.waitForFunction(()=>!JSON.parse(document.querySelector("canvas").dataset.renderStats).remaining,
                        null,{timeout});
                    if(x!==640) check(await rendered()>before,"beam did not wake the idle view");
                    const view=await state();
                    const t=Math.max(0,Math.min(1,(150000-view.eyeHeight)/110000));
                    check(!view.daylight && Math.abs(view.lamps-t*t*(3-2*t))<.001,"unexpected night power");
                    await page.screenshot({path:"beam-"+d+"-"+x+".png",timeout});
                    frames.push({x,y,...view});
                }
            }
            check(!errors.length,"night browser errors: "+errors.join(" | "));
            return {timing,frames,errors};
        }
        const orbit = await capture("globe", 0);
        check(orbit.tiles.visible[0]===12 && orbit.tiles.active<=3,"orbital tile priority");
        check(orbit.trackVertices>0,"Apollo footprint mesh missing");
        check(orbit.distance === 4200000 && !orbit.seed, "unexpected opening pose");
        check(orbit.fixed===1 && orbit.daylight===1 && orbit.lamps===0, "unexpected Apollo lighting");
        await page.keyboard.press("Space", {delay:180});
        await page.waitForTimeout(600);
        check((await state()).distance === orbit.distance, "Space started an automatic descent");
        await page.mouse.move(640, 360);
        await wheel(1200);
        const nearTiles=(await capture("km", 0)).tiles;
        check(!nearTiles.active && !nearTiles.ready.length && !nearTiles.visible.length,
            "orbital requests survived descent");
        await wheel(40);
        check(!(await capture("site", 0)).seed, "missed Apollo 11");
        for (const [d,k] of [[1,1],[.12,2],[.02,3]]) {
            await wheel(d);
            check(!(await capture("macro"+k, k)).seed, "Apollo site changed during zoom");
        }
        await wheel(40);
        const before = await state();
        await page.keyboard.press("KeyD", {delay:350});
        await page.waitForFunction(x => JSON.parse(document.querySelector("canvas").dataset.pose)[0] !== x,
            before.east, {timeout});
        await capture("pan", 0);
        await page.keyboard.press("Home", {delay:150});
        await settle(4200000);
        // Rotate from the Apollo anchor to the Copernicus inset with a real drag.
        await page.mouse.move(640, 360);
        await page.waitForTimeout(500);
        await page.mouse.down();
        await page.waitForTimeout(500);
        await page.mouse.move(792, 399, {steps:8});
        await page.waitForTimeout(500);
        await page.mouse.up();
        const target = await capture("picked", 0);
        check(target.fixed && target.sunlight.every((x,i)=>Math.abs(x-orbit.sunlight[i])<1e-6) &&
            Math.hypot(...target.eye.map((x,i)=>x-orbit.eye[i]))>1000000, "camera or Sun moved in the wrong frame");
        check(target.seed && Math.abs(target.lat-9.62)<.15 && Math.abs(target.lon+20.08)<.15,
            "missed Copernicus at "+target.lat+", "+target.lon);
        await page.mouse.move(640, 360);
        for (const [d,name] of [[250000,"cop250"],[5000,"cop5"],[1200,"copkm"]]) {
            await wheel(d);
            check((await capture(name, 0)).seed === target.seed, "landing target drift");
        }
        await wheel(17);
        const approach = await capture("approach17", 0);
        await page.mouse.move(640, 530);
        await page.waitForTimeout(600);
        await page.mouse.down();
        await page.waitForTimeout(150);
        await page.mouse.move(640, 185, {steps:20});
        await page.waitForTimeout(200);
        await page.mouse.up();
        await page.waitForTimeout(800);
        const low = await capture("grazing17", 3);
        // This view still spans 17 m at minimum clearance. Check full
        // coverage here and centimetre contact separately in web_eva_check.
        check(approach.shadowTexel>0 && low.shadowTexel>=approach.shadowTexel &&
            low.shadowTexel<.05, "17 m shadow footprint lost coverage or detail");
        check(Math.abs(low.distance-17)<.001 && Math.abs(low.eyeHeight-.02)<.0001 &&
            low.seed === approach.seed && low.lat === approach.lat && low.lon === approach.lon,
            "tilting moved the target or did not reach minimum clearance");
        await page.keyboard.press("KeyD", {delay:400});
        await page.waitForTimeout(400);
        const walked = await state();
        const delta = Math.hypot(walked.east-low.east, walked.south-low.south);
        check(delta>0 && delta<.04, "near-ground WASD travelled "+delta+" m");
        await page.keyboard.press("h", {delay:160});
        await settle(16);
        const horizon = await capture("horizon16");
        check(horizon.eyeHeight>1 && horizon.eyeHeight<6, "unexpected walking height");
        for (const key of ["globe", "site", "cop5"]) {
            check(frames.find(f => f.name === key).pages.readBytes > 0, key+" did not fetch STRATA pages");
        }
        await page.keyboard.press("Home", {delay:160});
        await settle(4200000);
        const marker=await page.evaluate(()=>{
            const nodes=[...document.querySelectorAll("#markers span")];
            const pin=nodes.find(el=>el.dataset.site!=="A11_LM");
            if(!pin)return null;
            const rect=pin.getBoundingClientRect();
            const row=Module.sites.find(s=>s[0]===pin.dataset.site);
            return {x:rect.x+rect.width/2,y:rect.y+rect.height/2,row};
        });
        check(marker, "missing orbital catalogue");
        await page.mouse.move(marker.x,marker.y);
        await page.waitForFunction(name=>!document.querySelector("#markerList").hidden &&
            document.querySelector("#markerList").textContent.includes(name),marker.row[1],{timeout});
        await page.screenshot({path:"catalogue.png",timeout});
        await page.mouse.click(marker.x,marker.y,{delay:180});
        await page.waitForTimeout(400);
        const chosen=await state();
        check(Math.abs(chosen.lat-marker.row[2])<.000001 && Math.abs(chosen.lon-marker.row[3])<.000001,
            "marker did not centre its catalogue position");
        // A wheel gesture keeps the ground under the pointer. The first
        // scroll must not snap the off-centre target to the disk centre.
        await page.keyboard.press("Home", {delay:150});
        await settle(4200000);
        await page.mouse.move(760, 360);
        await wheel(3000000);
        const mid=await state();
        check(mid.lon>orbit.lon+1 && mid.lon<orbit.lon+15, "off-axis orbit zoom");
        await wheel(40);
        const local=await state();
        check(local.seed && local.lon>mid.lon && local.east<0, "orbital anchor lost on descent");
        await wheel(.02);
        const close=await state();
        check(close.macro===3 && close.east>local.east+1, "off-axis macro zoom");
        await wheel(40);
        const reverse=await state();
        check(Math.hypot(reverse.east-local.east,reverse.south-local.south)<.03,
            "anchor drift after reverse zoom");
        frames.push({name:"offAxisOrbit", ...mid}, {name:"offAxisSite", ...local},
                    {name:"offAxisMacro", ...close}, {name:"offAxisReturn", ...reverse});
        check(!errors.length, "browser errors: "+errors.join(" | "));
        return {timing,frames,errors};
    } finally {
        page.off("pageerror", onError);
        page.off("console", onLog);
    }
}
