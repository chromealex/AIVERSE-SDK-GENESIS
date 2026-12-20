#!/usr/bin/env bash
# Unified WebGPU and WebGL 2 site. Run with the pinned emsdk active, Dawn
# Tint in TINT, Playwright available to node and Chrome installed on macOS.
# Surface assets can be reused from the ordinary web_build.sh build.
set -euo pipefail
: "${BUILD_ROOT:?Set BUILD_ROOT on the build volume}"
: "${AIVERSE_ROOT:?Set AIVERSE_ROOT to the SDK engine pin}"
: "${EMSDK:?Activate the AIVERSE emsdk}"
: "${TINT:?Set TINT to the host Dawn Tint executable}"
src=$(cd "$(dirname "$0")" && pwd)
build="$BUILD_ROOT/lunar-webgpu"
host="$BUILD_ROOT/lunar-webgpu-host"
assets="$BUILD_ROOT/lunar-web-assets"
site="$BUILD_ROOT/lunar-webgpu-site"
corpus="$build/captured"
tools="$AIVERSE_ROOT/tools/webgpu"
export PYTHONDONTWRITEBYTECODE=1
mkdir -p "$build" "$corpus" "$site"
if [[ ! -s "$assets/globe.glb" || ! -s "$assets/atlas.bin" ]] ||
   ! grep -aq polarCharts "$assets/globe.glb"; then
    # The preview UVs and streamed tiles must use the same polar chart.
    for step in assets atlas orbit; do python3 "$src/web_$step.py" --out "$assets"; done
fi
for x in {0..7}; do
    for y in {0..3}; do
        if [[ ! -s "$assets/orbit/${x}_${y}.jpg" || ! -s "$assets/orbit/color_${x}_${y}.jpg" ]]; then
            python3 "$src/web_orbit.py" --out "$assets"
            break 2
        fi
    done
done
tool=${GLSL_TOOL:-"$host/engine/aiverse_glsl_webgpu_spv"}
if [[ ! -x "$tool" ]]; then
    cmake -S "$src" -B "$host" -DCMAKE_BUILD_TYPE=Release "-DAIVERSE_ROOT=$AIVERSE_ROOT" \
        -DAIVERSE_VULKAN=ON -DAIVERSE_SPIRV_OPT=OFF
    cmake --build "$host" --target aiverse_glsl_webgpu_spv --parallel "${JOBS:-6}"
fi
emcmake cmake -S "$src" -B "$build" -DCMAKE_BUILD_TYPE=Release -DAIVERSE_WEBGPU=ON "-DAIVERSE_WEBGPU_PACK=$site/shaders.wgslpack" \
    "-DAIVERSE_ROOT=$AIVERSE_ROOT" "-DLUNAR_WEB_ASSETS=$assets" \
    "-DCMAKE_CXX_FLAGS=-ffile-prefix-map=$EMSDK=emsdk" \
    "-DCMAKE_C_FLAGS=-ffile-prefix-map=$EMSDK=emsdk"
cmake --build "$build" --target genesis_lunar_web --parallel "${JOBS:-6}"
python3 "$src/web_stage.py" "$build" "$site" --assets "$assets"

# Exercise the exact lunar player on a real WebGPU adapter. Receiver
# programs are requested only after an earlier pass has filled the atlas.
run_scene() {
    node - "$site" "$corpus" "$1" "$2" <<'JS'
const fs=require('node:fs'),path=require('node:path'),http=require('node:http');
const {chromium}=require('playwright');
const [root,corpus,distance,mode]=process.argv.slice(2);
const record=mode==='record';
const server=http.createServer((req,res)=>{
    const file=path.basename(req.url.split('?')[0])||'index.html';
    const src=path.join(root,file);
    if(!fs.existsSync(src)||!fs.statSync(src).isFile()) return res.writeHead(404).end();
    const types={'.html':'text/html','.js':'text/javascript'};
    res.writeHead(200,{'Content-Type':types[path.extname(file)]||'application/octet-stream'});
    fs.createReadStream(src).pipe(res);
});
(async()=>{
    await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
    const mac=process.platform==='darwin';
    const browser=await chromium.launch(mac ? {channel:'chrome',args:['--use-angle=metal']} : {});
    try {
        const tab=await browser.newPage({viewport:{width:720,height:410}});
        let gpu=false,failed=false;
        tab.on('console',message=>{
            const text=message.text();
            if (/\[gfx\] WebGPU .+\(surface /.test(text)) gpu=true;
            if (/WebGPU error|WebGPU device lost|reloading on WebGL2/.test(text)) failed=true;
        });
        tab.on('pageerror',()=>{failed=true});
        const flight=distance==='flight';
        const query=new URLSearchParams();
        query.set('time',flight?'16.48':'13');
        if(!flight)query.set('landing',distance);
        if(record)query.set('wgslrecord','1');
        await tab.goto('http://127.0.0.1:'+server.address().port+'/index.html?'+query);
        await tab.waitForFunction(()=>window.Module?.surfaceReady,{},{timeout:60000});
        if (flight) {
            // Turn the observer onto the night side before descent. This
            // captures the solar disc and local inspection light programs
            // that a direct Apollo landing never requests.
            await tab.mouse.move(710,180);
            await tab.mouse.down();
            await tab.waitForTimeout(200);
            await tab.mouse.move(410,180,{steps:10});
            await tab.mouse.up();
            await tab.waitForFunction(()=>document.querySelector('canvas').dataset.daylight==='0',
                {},{timeout:10000});
            // Moving down through the intermediate terrain levels requests
            // programs that a direct landing or an orbit-only run never sees.
            for (const [key,goal] of [['1',4200000],['6',40],['h',16],['h',16],['7',4],['9',.085],['0',.02]]) {
                await tab.keyboard.press(key,{delay:180});
                await tab.waitForFunction(target=>{
                    const pose=document.querySelector('canvas').dataset.pose;
                    return !!pose && Math.abs(Math.log(JSON.parse(pose)[2]/target))<.0002;
                },goal,{timeout:90000});
                await tab.waitForTimeout(800);
                if (failed) throw Error('WebGPU failure during flight at '+goal+' m');
                if (goal<=40 && !await tab.evaluate(()=>Number(document.querySelector('canvas').dataset.lamps)>.99))
                    throw Error('Night descent missing inspection lights');
                console.log('flight',goal,'m',key);
            }
        }
        await tab.waitForFunction(()=>JSON.parse(document.querySelector('canvas').dataset.sunVsm||'{}').draws>0,
            {},{timeout:record?5000:20000}).catch(()=>{});
        const result=await tab.evaluate(()=>({
            sun:JSON.parse(document.querySelector('canvas').dataset.sunVsm||'{}'),
            misses:window.Module?.aiverseWgslMisses||[]
        }));
        if (!gpu||failed) throw Error('WebGPU initialization or device failure');
        for (const p of result.misses) {
            if (!record || !/^[0-9a-f]{16}$/.test(p.v) || !/^[0-9a-f]{16}$/.test(p.f))
                throw Error('Unexpected missing shader');
            fs.writeFileSync(path.join(corpus,p.v+'.vert.glsl'),p.vs);
            fs.writeFileSync(path.join(corpus,p.f+'.frag.glsl'),p.fs);
            fs.writeFileSync(path.join(corpus,p.v+'-'+p.f+'.pair'),'');
        }
        console.log(distance+' m',result.sun,'missing',result.misses.length);
        if (result.misses.length) process.exitCode=3;
        else if (!result.sun.admitted || !result.sun.draws || result.sun.fallbacks)
            throw Error('SunVSM receiver did not draw cleanly');
    } finally { await browser.close(); }
})().catch(err=>{console.error(err.message);process.exitCode=1}).finally(()=>server.close());
JS
}
for pass in {1..6}; do
    missing=0
    for distance in 16 0.02 flight; do
        run_scene "$distance" record || { code=$?; [[ $code == 3 ]] || exit "$code"; missing=1; }
    done
    # Record skinned suit, flag, impact and flashlight permutations too.
    node "$src/web_eva_check.cjs" "$site" "" "$corpus" || { code=$?; [[ $code == 3 ]] || exit "$code"; missing=1; }
    [[ $missing == 1 ]] || break
    python3 "$tools/wgsl_corpus.py" --corpus "$corpus" --out "$build/wgsl" \
        --tint "$TINT" --glsl-tool "$tool" --jobs "${JOBS:-6}"
    python3 "$tools/wgsl_pack.py" --wgsl "$build/wgsl" --out "$site/shaders.wgslpack"
done
for distance in 16 0.02 flight; do run_scene "$distance" play; done
echo 'Automatic WebGPU with WebGL 2 fallback. Open index.html without graphics parameters.'
node "$src/web_backend_check.cjs" "$site"
