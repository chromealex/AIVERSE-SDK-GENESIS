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
        const pages = JSON.parse(d.strataPages || "{}")[distance > 630000 ? "globe" : "ground"];
        return {east, south, distance, lat, lon, seed, strata:d.strata, macro:Number(d.macro), pages};
    });
    const capture = async (name, macro) => {
        await page.waitForFunction(() => {
            const d = document.querySelector("canvas").dataset;
            const source = JSON.parse(d.pose)[2] > 630000 ? "globe" : "ground";
            const p = JSON.parse(d.strataPages || "{}")[source];
            return p?.faults || (p?.ready && !p.pending && d.strata && d.strata !== "OFF");
        }, null, {timeout});
        const pose = await state();
        check(pose.pages && !pose.pages.faults && pose.pages.activeBytes <= pose.pages.budgetBytes,
            name+" failed STRATA residency");
        check(pose.macro === macro, name+" unexpected MACRO "+pose.macro);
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
        const orbit = await capture("globe", 0);
        check(orbit.distance === 4200000 && !orbit.seed, "unexpected opening pose");
        await page.keyboard.press("Space", {delay:180});
        await page.waitForTimeout(600);
        check((await state()).distance === orbit.distance, "Space started an automatic descent");
        await wheel(1200);
        await capture("km", 0);
        await wheel(40);
        check(!(await capture("site", 0)).seed, "missed Apollo 11");
        for (const [d,k] of [[.5,1],[.12,2],[.02,3]]) {
            await wheel(d);
            await capture("macro"+k, k);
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
        await page.mouse.down();
        await page.waitForTimeout(500);
        await page.mouse.move(792, 399, {steps:8});
        await page.waitForTimeout(500);
        await page.mouse.up();
        const target = await capture("picked", 0);
        check(target.seed && Math.abs(target.lat-9.62)<.15 && Math.abs(target.lon+20.08)<.15,
            "missed Copernicus at "+target.lat+", "+target.lon);
        for (const [d,name] of [[250000,"cop250"],[5000,"cop5"],[1200,"copkm"]]) {
            await wheel(d);
            check((await capture(name, 0)).seed === target.seed, "landing target drift");
        }
        for (const key of ["globe", "site", "cop5"]) {
            check(frames.find(f => f.name === key).pages.readBytes > 0, key+" did not fetch STRATA pages");
        }
        check(!errors.length, "browser errors: "+errors.join(" | "));
        return {timing,frames,errors};
    } finally {
        page.off("pageerror", onError);
        page.off("console", onLog);
    }
}
