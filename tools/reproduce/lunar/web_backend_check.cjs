// Exercise the packaged entry point, including PlatformWeb's fallback paths.
const {chromium}=require("playwright");
const fs=require("node:fs"),http=require("node:http"),path=require("node:path");
const assert=require("node:assert/strict");
const root=process.argv[2];
const server=http.createServer((req,res)=>{
    const file=path.join(root,path.basename(req.url.split("?")[0])||"index.html");
    if(!fs.existsSync(file)||!fs.statSync(file).isFile())return res.writeHead(404).end();
    const mime={".html":"text/html",".js":"text/javascript"};
    res.writeHead(200,{"Content-Type":mime[path.extname(file)]||"application/octet-stream"});
    fs.createReadStream(file).pipe(res);
});
(async()=>{
    await new Promise(resolve=>server.listen(0,"127.0.0.1",resolve));
    const base=process.argv[3]||"http://127.0.0.1:"+server.address().port+"/";
    const browser=await chromium.launch(process.platform==="darwin"?{channel:"chrome",args:["--use-angle=metal"]}:{});
    try {
        for(const mode of ["auto","no-api","no-pack","webgl2"]){
            const page=await browser.newPage({viewport:{width:960,height:600}});
            const errors=[];
            page.on("pageerror",err=>errors.push(err.message));
            page.on("console",m=>{
                if(/WebGPU error|WebGPU device lost/.test(m.text())) errors.push(m.text());
            });
            if(mode==="no-api")await page.addInitScript(()=>Object.defineProperty(navigator,"gpu",{value:undefined}));
            if(mode==="no-pack")await page.route("**/shaders.wgslpack*",r=>r.fulfill({status:404,body:""}));
            const expected=mode==="auto"?"webgpu":"webgl2";
            const url=new URL(base);
            if(mode==="webgl2")url.searchParams.set("gfx","webgl2");
            const visit=async()=>{
                await page.goto(url.href);
                await page.waitForFunction(()=>performance.getEntriesByName("lunar-site-ready").length,null,{timeout:60000});
                assert.equal(page.url(),url.href);
                const result=await page.evaluate(()=>{
                    const c=document.querySelector("canvas");
                    return [c.dataset.backend,!!c.getContext(c.dataset.backend),performance.getEntriesByName("lunar-ready")[0]?.startTime];
                });
                assert.deepEqual(result.slice(0,2),[expected,true]);
                console.log(mode,expected,Math.round(result[2]),"ms");
            };
            await visit();
            if(mode==="auto")await visit();
            url.searchParams.set("site","Surveyor5");
            url.searchParams.set("distance","11");
            url.searchParams.set("time","13");
            url.hash="surface";
            await visit();
            await page.waitForFunction(gpu=>{
                const d=document.querySelector("canvas").dataset;
                if(!JSON.parse(d.hardware||"[]").includes("surveyor"))return false;
                const s=JSON.parse(d.sunVsm||"{}");
                return gpu?s.admitted&&s.draws>0&&!s.fallbacks:d.strata&&d.strata!=="OFF";
            },expected==="webgpu",{timeout:45000});
            assert.deepEqual(errors,[]);
            await page.close();
        }
    } finally {await browser.close()}
})().catch(err=>{console.error(err.message);process.exitCode=1}).finally(()=>server.close());
