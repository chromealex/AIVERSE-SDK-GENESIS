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
        const errors=[],files=new Set();
        page.on("pageerror",e=>errors.push(e.message));
        page.on("request",r=>files.add(path.basename(new URL(r.url()).pathname)));
        await page.goto(base);
        await page.waitForFunction(()=>performance.getEntriesByName("lunar-site-ready").length);
        const {sites,hardware}=await page.evaluate(()=>({sites:Module.sites,hardware:Module.hardware}));
        const modelled=sites.filter(s=>hardware[s[5]]);
        assert.equal(new Set(sites.map(s=>s[0])).size,sites.length);
        assert.equal(modelled.length,73);
        assert.equal(Object.keys(hardware).length,22);
        for(const m of Object.values(hardware))assert(!files.has(m.path),"Orbital hardware fetch");
        for(const [id,,,,,kind] of modelled){
            if(process.argv[3]&&!new RegExp(process.argv[3]).test(id))continue;
            files.clear();
            await page.goto(base+"?gfx=webgl2&time=10&distance=14&site="+encodeURIComponent(id));
            await page.waitForFunction(([id,kind])=>{
                const d=document.querySelector("canvas").dataset;
                return document.querySelector("#guide").dataset.site===id &&
                    Math.abs(JSON.parse(d.pose)[2]-14)<.01 &&
                    (!Module.hardware[kind]||JSON.parse(d.hardware).includes(kind));
            },[id,kind],{timeout:25000}).catch(async()=>{console.log(await page.evaluate(()=>[Module.startSite,Module.sites[Module.startSite],document.querySelector("canvas").dataset.pose,document.querySelector("canvas").dataset.hardware]));throw Error("Failed at "+id+" "+errors.join(" "))});
            const pos=await page.evaluate(id=>{
                const pin=Array.from(document.querySelectorAll("#markers span")).find(n=>n.dataset.site===id);
                if(!pin)return null;
                const r=pin.getBoundingClientRect();
                return [r.x+r.width/2,r.y+r.height/2];
            },id);
            // Rover markers are lifted 45 cm clear of the tracks at 14 m range.
            const parked=["lrv","lunokhod","yutu","pragyan"].includes(kind);
            assert(pos && Math.abs(pos[0]-480)<5 && Math.abs(pos[1]-(parked?341:360))<5,id+" pin away from target "+pos);
            if(hardware[kind])assert(files.has(hardware[kind].path),id+" missing demand fetch");
            if(hardware[kind]){
                const [index,count,gap,depth]=await page.evaluate(()=>
                    JSON.parse(document.querySelector("canvas").dataset.contact||"[]"));
                assert.equal(sites[index]?.[0],id,id+" stale contact");
                // Wheel vertices at the rut shoulders include the stamped trough
                // and 7.5 mm cleats. Keep the original 8 mm allowance beyond it.
                const tread=parked?({yutu:.009,pragyan:.006}[kind]||.018)+.0075:0;
                // A rover rests on its highest cleat, so one wheel may hang by a
                // cleat, or sink by one more where the rut has crumbled. The
                // Luna landers press their feet 2 cm into the soil.
                const cleat=parked?.0075:0,sunk=/^Luna(16|20|24)$/.test(id)?.0125:kind==="impact"?.001:0;
                if(!(count>=3 && gap<=.0011+cleat && depth<=.008+tread+cleat+sunk)){
                    console.error("Invalid ground contact",id,count,gap,depth);
                    process.exitCode=1;
                }
                console.log("contacts",id,count,gap,depth);
            }
            assert.deepEqual(errors,[]);
            console.log(id,kind,pos);
        }
        await page.goto(base+"?gfx=webgl2&site=LRO");
        await page.waitForFunction(()=>Number(document.querySelector("canvas").dataset.lroRange)>1000);
        await page.waitForFunction(()=>Module.lroLoaded);
        assert(files.has(hardware.lro.path));
        await page.waitForFunction(()=>Number(document.querySelector("canvas").dataset.lroRange)<16);
        assert.equal(await page.locator("#inspectLro").count(),0);
        await page.waitForFunction(()=>{
            const t=JSON.parse(document.querySelector("canvas").dataset.orbitTiles||"{}");
            return t.visible?.length && t.visible.every(id=>t.loaded.includes(id));
        });
        await page.mouse.move(480,320);
        for(let i=0;i<9;++i)await page.mouse.wheel(0,120);
        await page.waitForFunction(()=>!document.body.classList.contains("tracking"));
        await page.goto(base+"?gfx=webgl2&crater=Titov&distance=0.02&time=8.6");
        await page.waitForFunction(()=>document.querySelector("canvas").dataset.macro==="3");
        const focus=()=>page.evaluate(()=>JSON.parse(document.querySelector("canvas").dataset.macroFocus));
        const before=await focus();
        await page.mouse.move(450,395);
        await page.mouse.down();
        await page.mouse.move(450,241,{steps:14});
        await page.mouse.up();
        await page.waitForFunction(()=>JSON.parse(document.querySelector("canvas").dataset.macroFocus)[4]<.16);
        const after=await focus();
        assert(Math.hypot(after[0]-before[0],after[1]-before[1])>.015);
        assert.deepEqual(errors,[]);
        // The same camera clearance resolves loose soil at level two,
        // then level three when a nearby stone fills the sightline.
        await page.goto(base+"?gfx=webgl2&crater=Titov&distance=0.085&time=8.6");
        await page.waitForFunction(()=>document.querySelector("canvas").dataset.macro==="2");
        await page.keyboard.down("s");
        await page.waitForFunction(()=>JSON.parse(document.querySelector("canvas").dataset.pose)[1]>.585);
        await page.keyboard.up("s");
        await page.waitForFunction(()=>document.querySelector("canvas").dataset.macro==="3");
        assert.deepEqual(errors,[]);
        console.log("Orbiter and macro focus passed");
    } finally {await browser.close()}
})().catch(e=>{console.error(e.message);process.exitCode=1}).finally(()=>server.close());
