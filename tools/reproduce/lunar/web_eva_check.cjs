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
        assert.deepEqual(errors,[]);
        if(missing)process.exitCode=3;
        else console.log("EVA PASS");
    } finally {await browser.close()}
})().catch(e=>{console.error(e.message);process.exitCode=1}).finally(()=>server.close());
