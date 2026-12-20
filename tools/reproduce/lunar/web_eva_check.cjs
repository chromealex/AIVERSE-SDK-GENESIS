// Run with Playwright and a staged web build. Verify the actual network
// requests, decoded GPU model inventory and the projected marker per site.
const {chromium}=require("playwright");
const fs=require("node:fs"),path=require("node:path"),http=require("node:http");
const assert=require("node:assert/strict");
const root=process.argv[2];
const server=http.createServer((req,res)=>{
    const file=path.join(root,path.basename(req.url.split("?")[0])||"index.html");
    if(!fs.existsSync(file)){res.writeHead(404);res.end();return}
    const type={".js":"text/javascript",".html":"text/html"}[path.extname(file)]||"application/octet-stream";
    res.writeHead(200,{"Content-Type":type});
    fs.createReadStream(file).pipe(res);
});
(async()=>{
    await new Promise(resolve=>server.listen(0,"127.0.0.1",resolve));
    const base="http://127.0.0.1:"+server.address().port+"/";
    const browser=await chromium.launch({channel:"chrome"});
    try {
        const page=await browser.newPage({viewport:{width:960,height:720}});
        const errors=[];
        let missing=0;
        const corpus=process.argv[4];
        const backend=corpus?"webgpu&wgslrecord=1":"webgl2";
        async function record(){
            if(!corpus)return;
            const programs=await page.evaluate(()=>window.Module.aiverseWgslMisses||[]);
            for(const p of programs){
                assert(/^[0-9a-f]{16}$/.test(p.v)&&/^[0-9a-f]{16}$/.test(p.f));
                fs.writeFileSync(path.join(corpus,p.v+".vert.glsl"),p.vs);
                fs.writeFileSync(path.join(corpus,p.f+".frag.glsl"),p.fs);
                fs.writeFileSync(path.join(corpus,p.v+"-"+p.f+".pair"),"");
            }
            missing+=programs.length;
            console.log("New programs",programs.length);
        }
        page.on("pageerror",e=>{errors.push(e.message);console.error(e.message.slice(0,120))});
        page.setDefaultTimeout(20000);
        const capture=async name=>{
            if(process.argv[3])await page.screenshot({path:path.join(process.argv[3],name+".png")});
        };
        await page.goto(base+"?site=A11_LM&distance=14&time=10&gfx="+backend);
        await page.waitForFunction(()=>document.querySelector("canvas").dataset.hardware?.includes("lm11"));
        await record();
        await capture("flag");
        const box=await page.locator('#eva [data-tool="8"]').boundingBox();
        await page.mouse.click(box.x+box.width/2,box.y+box.height/2);
        await page.waitForFunction(()=>document.querySelector("canvas").dataset.hardware.includes("suit"));
        const state=()=>page.evaluate(()=>JSON.parse(document.querySelector("canvas").dataset.eva));
        console.log("entered",await state());
        assert(await page.locator("#visor").isVisible());
        await page.waitForFunction(()=>air?.ctx.state==="running");
        for(const enabled of [false,true]){
            const sound=await page.locator('#eva [data-tool="10"]').boundingBox();
            await page.mouse.click(sound.x+12,sound.y+15);
            await page.waitForFunction(on=>on?air?.ctx.state==="running":air===null,enabled);
        }
        await page.waitForTimeout(500);
        await capture("helmet");
        await page.keyboard.down("w");
        await page.waitForFunction(()=>JSON.parse(document.querySelector("canvas").dataset.eva)[3]>.3);
        await page.keyboard.down("Shift");
        await page.waitForFunction(()=>JSON.parse(document.querySelector("canvas").dataset.eva)[3]>.7);
        await page.waitForFunction(()=>Number(document.querySelector("canvas").dataset.steps)>=2);
        await page.keyboard.up("Shift");
        await page.keyboard.up("w");
        await page.keyboard.press("Space");
        await page.waitForFunction(()=>JSON.parse(document.querySelector("canvas").dataset.eva)[2]>.25);
        console.log("jump",await state());
        await page.waitForFunction(()=>JSON.parse(document.querySelector("canvas").dataset.eva)[2]===0);
        await page.mouse.move(440,160);
        await page.mouse.down();
        await page.mouse.move(440,600,{steps:12});
        await page.mouse.up();
        await page.waitForTimeout(500);
        await capture("boots");
        await page.keyboard.press("k");
        await page.waitForFunction(()=>{
            const t=new Date();
            return document.querySelector("#clock").textContent.includes(t.toTimeString().slice(0,5));
        });
        await page.keyboard.press("f");
        await page.waitForFunction(()=>!document.querySelector("canvas").dataset.hardware.includes("suit"));
        assert(await page.evaluate(()=>air===null && document.querySelector("#visor").hidden && Number(document.querySelector("canvas").dataset.steps)>=4));
        await record();
        await page.goto(base+"?site=Surveyor5&time=0&distance=7&gfx="+backend);
        await page.waitForFunction(()=>document.querySelector("canvas").dataset.hardware?.includes("surveyor"));
        await page.waitForTimeout(800);
        await capture("beam");
        await record();
        await page.goto(base+"?site=S5_Retrorocket&time=13&distance=5&gfx="+backend);
        await page.waitForFunction(()=>document.querySelector("canvas").dataset.hardware?.includes("impact"));
        await page.waitForTimeout(500);
        await capture("debris");
        await record();
        // Keep the solar phase fixed across a surface pick and a catalogue flight.
        const clockPage=await browser.newPage({viewport:{width:960,height:720}});
        await clockPage.clock.setFixedTime(new Date(2026,1,1,12,34));
        const readClock=()=>clockPage.evaluate(()=>{
            const d=document.querySelector("canvas").dataset;
            return {minute:Number(d.solarMinutes),sun:JSON.parse(d.sunDirection),lon:JSON.parse(d.location)[1]};
        });
        for(const query of ["","&time=8.5"]){
            await clockPage.goto(base+"?gfx="+backend+query);
            await clockPage.waitForFunction(()=>document.querySelector("#markers span") &&
                document.querySelector("canvas").dataset.solarMinutes);
            const first=await readClock();
            assert.equal(first.minute,query?510:754);
            for(const marker of [false,true]){
                const before=await readClock();
                const [x,y]=marker?await clockPage.evaluate(()=>{
                    const pin=[...document.querySelectorAll("#markers span")].find(el=>
                        Math.abs(Module.sites.find(row=>row[0]===el.dataset.site)[3]-JSON.parse(document.querySelector("canvas").dataset.location)[1])>5);
                    const rect=pin.getBoundingClientRect();
                    return [rect.x+rect.width/2,rect.y+rect.height/2];
                }):[560,360];
                await clockPage.mouse.move(x,y);
                await clockPage.mouse.click(x,y,{delay:160});
                await clockPage.waitForFunction(lon=>Math.abs(JSON.parse(document.querySelector("canvas").dataset.location)[1]-lon)>.1,before.lon);
                const after=await readClock();
                assert.equal(after.minute,first.minute);
                assert.deepEqual(after.sun,first.sun);
            }
            console.log("Clock stable across picks",first.minute);
        }
        // Inject an unmodelled coordinate into the test page only. Keep the
        // production catalogue free of QA locations.
        const slope=await browser.newPage({viewport:{width:980,height:550}});
        await slope.route("**/*",async route=>{
            if(route.request().resourceType()!=="document")return route.continue();
            const response=await route.fetch();
            const body=(await response.text()).replace(/const sites=\[/,
                'const sites=[["test","test",21.80495,-163.81533],');
            await route.fulfill({response,body});
        });
        await slope.goto(base+"?gfx=webgl2&site=test&time=17.23334&distance=2100");
        await slope.waitForFunction(()=>{
            const data=document.querySelector("canvas").dataset;
            return data.eyeHeight && Math.abs(JSON.parse(data.pose)[2]-2100)<1;
        });
        await slope.mouse.move(350,380);
        await slope.mouse.down();
        const samples=[];
        for(const y of [280,240,200,196,192]){
            await slope.mouse.move(350,y,{steps:5});
            await slope.waitForFunction(expected=>Math.abs(Number(document.querySelector("canvas").dataset.tiltPitch)-expected)<.003,
                .90+(y-380)*.004);
            samples.push(await slope.evaluate(()=>Number(document.querySelector("canvas").dataset.shadowTexel)));
        }
        await slope.mouse.up();
        assert(Math.min(...samples)>0 && Math.max(...samples)-Math.min(...samples)<.001);
        console.log("Tilt texels",samples);
        // The entire eye-to-target segment must stay in the shadow
        // footprint when clearance collapses under a grazing camera.
        await slope.goto(base+"?gfx=webgl2&site=test&time=6.6&distance=1.1");
        await slope.waitForFunction(()=>{
            const d=document.querySelector("canvas").dataset;
            return +d.shadowTexel>0 && Math.abs(JSON.parse(d.pose)[2]-1.1)<.001;
        });
        const texel=()=>slope.evaluate(()=>+document.querySelector("canvas").dataset.shadowTexel);
        const initial=await texel();
        await slope.mouse.move(450,395);
        await slope.mouse.down();
        await slope.mouse.move(450,171,{steps:14});
        await slope.mouse.up();
        await slope.waitForFunction(()=>{
            const d=document.querySelector("canvas").dataset;
            return +d.eyeHeight<.25 && JSON.parse(d.lens||"[]")[1]===1;
        });
        const grazing=await texel();
        assert(grazing>=initial && grazing<.008,"grazing fit lost coverage or contact detail");
        console.log("Close shadow texels",initial,grazing);
        // The same subject must keep its tone when the eye enters Macro 1.
        await slope.unroute("**/*");
        await slope.route("**/*",async route=>{
            if(route.request().resourceType()!=="document")return route.continue();
            const response=await route.fetch();
            const body=(await response.text()).replace(/const sites=\[/,
                'const sites=[["test","test",30.46378,-158.51863],');
            await route.fulfill({response,body});
        });
        await slope.goto(base+"?gfx=webgl2&site=test&time=12.95&distance=13.9");
        await slope.waitForFunction(()=>Math.abs(JSON.parse(document.querySelector("canvas").dataset.pose||"[]")[2]-13.9)<.001);
        await slope.addStyleTag({content:"#markers,#guide,#markerList{display:none!important}"});
        await slope.mouse.move(450,395);
        await slope.mouse.down();
        const tones=[];
        for(const y of [285,245,213,200]){
            await slope.mouse.move(450,y,{steps:10});
            await slope.waitForTimeout(650);
            const png=await slope.screenshot({clip:{x:250,y:250,width:480,height:45}});
            tones.push(await slope.evaluate(async data=>{
                const bitmap=await createImageBitmap(new Blob([Uint8Array.from(atob(data),v=>v.charCodeAt(0))]));
                const context=new OffscreenCanvas(480,45).getContext("2d");
                context.drawImage(bitmap,0,0);
                const rgba=context.getImageData(0,0,480,45).data;
                let green=0;
                for(let i=1;i<rgba.length;i+=4)green+=rgba[i];
                return green/(480*45);
            },png.toString("base64")));
        }
        await slope.mouse.up();
        console.log("Tilt tone",tones);
        assert(Math.min(...tones)>60 && Math.max(...tones)-Math.min(...tones)<10);
        await slope.close();
        await clockPage.close();
        assert.deepEqual(errors,[]);
        if(missing)process.exitCode=3;
        else console.log("EVA PASS");
    } finally {await browser.close()}
})().catch(e=>{console.error(e.message);process.exitCode=1}).finally(()=>server.close());
