// Run with node web_shadow_flight.cjs <packaged directory> [webgpu|webgl2].
// Use a local test fixture to start at the crater without adding a public site.
const {chromium}=require("playwright");
const fs=require("node:fs"),http=require("node:http"),path=require("node:path");
const assert=require("node:assert/strict");
const root=process.argv[2],backend=process.argv[3]||"webgpu";
const html=fs.readFileSync(path.join(root,"index.html"),"utf8").replace("Module.sites=sites;",`
    const crater=sites.find(s=>s[0]==="S5_Retrorocket");
    crater[2]=43.08318;
    crater[3]=-120.70069;
    Module.sites=sites;`);
const server=http.createServer((req,res)=>{
    const name=path.basename(req.url.split("?")[0]);
    if(name==="index.html")return res.writeHead(200,{"Content-Type":"text/html"}).end(html);
    const file=path.join(root,name);
    if(!name||!fs.existsSync(file)||!fs.statSync(file).isFile())return res.writeHead(404).end();
    res.writeHead(200,{"Content-Type":name.endsWith(".js")?"text/javascript":"application/octet-stream"});
    fs.createReadStream(file).pipe(res);
});
(async()=>{
    const browser=await chromium.launch(process.platform==="darwin"?{channel:"chrome",args:["--use-angle=metal"]}:{});
    try {
        await new Promise(resolve=>server.listen(0,"127.0.0.1",resolve));
        const page=await browser.newPage({viewport:{width:1041,height:1239}});
        const errors=[];
        page.on("pageerror",error=>errors.push(error.message));
        page.on("console",m=>{if(/WebGPU error|device lost/i.test(m.text()))errors.push(m.text())});
        await page.goto("http://127.0.0.1:"+server.address().port+
            "/index.html?site=S5_Retrorocket&distance=19400&time=6.866666666666667&gfx="+backend);
        await page.waitForFunction(()=>performance.getEntriesByName("lunar-site-ready").length,null,{timeout:60000});
        const settle=()=>page.waitForFunction(()=>{
            const d=document.querySelector("canvas").dataset;
            return d.renderStats && JSON.parse(d.renderStats).remaining===0 && +d.shadowTexel>0;
        });
        await settle();
        await page.mouse.move(520,620);
        await page.mouse.down();
        await page.waitForTimeout(1100);
        await page.mouse.move(520,578);
        await page.waitForFunction(()=>+document.querySelector("canvas").dataset.tiltPitch<.75);
        await page.mouse.up();
        await page.waitForTimeout(1100);
        await settle();
        const d=await page.evaluate(()=>{
            const c=document.querySelector("canvas"),d=c.dataset;
            window.framesSeen=[];
            new MutationObserver(()=>window.framesSeen.push([performance.now(),JSON.parse(d.pose)[2],+d.shadowTexel]))
                .observe(c,{attributes:true,attributeFilter:["data-render-stats"]});
            return {...d};
        });
        assert.equal(d.backend,backend);
        assert(Math.abs(+d.eyeHeight-10900)<250,"unexpected camera clearance");
        assert.equal(+d.solarMinutes,412);
        const [lat,lon]=JSON.parse(d.location);
        assert(Math.abs(lat-43.08318)<.00001 && Math.abs(lon+120.70069)<.00001);
        console.log(backend,Math.round(d.eyeHeight),"m",d.tiltPitch,"rad");
        if(process.argv[4])await page.screenshot({path:process.argv[4]+"-start.png"});
        // Keep the cursor on the same shaded patch. A live depth map alone
        // does not prove that the far wall is still included in that map.
        const x=660,y=860;
        const patch=async(px=x,py=y)=>{
            const shot=await page.screenshot({clip:{x:px-10,y:py-10,width:20,height:20}});
            return page.evaluate(async png=>{
                const blob=await (await fetch("data:image/png;base64,"+png)).blob();
                const image=await createImageBitmap(blob);
                const ctx=new OffscreenCanvas(20,20).getContext("2d");
                ctx.drawImage(image,0,0);
                image.close();
                const pixels=ctx.getImageData(0,0,20,20).data;
                let sum=0;
                for(let i=0;i<pixels.length;i+=4)sum+=pixels[i];
                return Math.round(sum/400);
            },shot.toString("base64"));
        };
        await page.mouse.move(x,y);
        assert(await patch(520,510)>20,"expected illuminated terrain above the rim");
        const samples=[await patch()];
        for(let i=0;i<28;i++){
            const delta=i<14?-240:240;
            await page.mouse.wheel(0,delta);
            await page.waitForTimeout(1150);
            await settle();
            samples.push(await patch());
            if(i===13){
                const range=await page.evaluate(()=>JSON.parse(document.querySelector("canvas").dataset.pose)[2]);
                assert(range<110,"did not reach local shadows");
            }
        }
        console.log("Cursor shadow",samples.join(" "));
        assert(Math.max(...samples)<20,"sunward terrain clipped from the shadow map");
        await page.mouse.move(520,620);
        let slowest=0;
        for(const key of ["Equal","Minus"]){
            await page.evaluate(()=>window.framesSeen.length=0);
            await page.keyboard.down(key);
            await page.waitForTimeout(1700);
            await page.keyboard.up(key);
            const frames=await page.evaluate(()=>window.framesSeen.slice());
            assert(frames.length>=2);
            const ratio=frames.at(-1)[1]/frames[0][1];
            assert(key==="Equal"?ratio<.5:ratio>2,"zoom stalled");
            assert(frames.every(([,r,t])=>t>0 && t/r<.003),"missing or excessively coarse local map");
            const times=frames.slice(1).map(([time],i)=>time-frames[i][0]).sort((a,b)=>a-b);
            const median=times[Math.floor(times.length*.5)],p95=times[Math.floor(times.length*.95)];
            console.log(key,frames.length,"frames",Math.round(frames[0][1]),Math.round(frames.at(-1)[1]),
                "m, median/p95 ms",Math.round(median),Math.round(p95));
            slowest=Math.max(slowest,p95);
            await settle();
            if(process.argv[4])await page.screenshot({path:process.argv[4]+"-"+key+".png"});
        }
        assert.deepEqual(errors,[]);
        // Broad regression guard for the native GPU run, not an FPS guarantee.
        assert(slowest<200,"sustained aerial shadow stall");
    } finally {await browser.close();server.close()}
})().catch(error=>{console.error(error);process.exitCode=1});
