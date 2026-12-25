async page=>{
  await page.setViewportSize({width:1280,height:720});
  await page.reload({waitUntil:"domcontentloaded"});
  const wait=async function(fn){await page.waitForFunction(fn,null,{timeout:50000})};
  await wait(()=>!!performance.getEntriesByName("lunar-site-ready").length);
  await page.keyboard.press("6",{delay:140});
  await wait(()=>{const d=document.querySelector("canvas").dataset;return JSON.parse(d.pose)[2]===40&&d.strata!=="OFF"});
  const snap=async(name)=>{await page.waitForTimeout(500);await page.screenshot({path:name+".png"})};
  await snap("beforeWalk");
  await page.evaluate(()=>{
    let rows=window.walk=[];
    const frame=()=>{
      const d=document.querySelector("canvas").dataset;
      const coords=JSON.parse(d.location),pose=JSON.parse(d.pose);
      rows.push([Math.round(performance.now()),...coords,...pose,document.querySelector(".caption").textContent]);
      if(!window.doneWalking)requestAnimationFrame(frame);
    }; frame();
  });
  await page.keyboard.down("d");
  try{await wait(()=>window.walk.some(row=>row[3]&&row[4]>25))}finally{await page.keyboard.up("d")}
  await page.waitForTimeout(300);
  const summary=await page.evaluate(()=>{
    window.doneWalking=true;
    const rows=window.walk;
    const first=rows[0],last=rows.at(-1),idx=rows.findIndex(r=>r[3]!==0);
    const scale=1737400*Math.PI/180*Math.cos(first[1]*Math.PI/180);
    const dx=rows.slice(1).map((r,i)=>(r[2]-rows[i][2])*scale);
    const dt=rows.slice(1).map((r,i)=>r[0]-rows[i][0]);
    return {first,before:rows[idx-1],after:rows[idx],last,metres:(last[2]-first[2])*scale,
      frames:rows.length,maxFrameMs:Math.max(...dt),rebaseMs:dt[idx-1],
      minStep:Math.min(...dx),maxStep:Math.max(...dx),distances:[...new Set(rows.map(r=>r[6]))],
      badCoords:rows.filter(r=>!r[7].includes(r[1].toFixed(5))||!r[7].includes(r[2].toFixed(5))).length};
  });
  await wait(()=>{const d=document.querySelector("canvas").dataset;return JSON.parse(d.strataPages).ground?.ready&&d.strata!=="OFF"});
  await snap("afterWalk");
  await page.mouse.move(640,495);await page.mouse.down();await page.waitForTimeout(100);
  await page.mouse.move(640,260,{steps:18});await page.waitForTimeout(100);
  await page.mouse.up();await snap("tiltWalk");
  summary.afterTilt=await page.evaluate(()=>{const d=document.querySelector("canvas").dataset;return [d.location,d.pose,d.strata,JSON.parse(d.strataPages).ground?.faults]});
  if(summary.metres<200 || summary.minStep<-.01 || summary.badCoords ||
      summary.distances.some(d=>Math.abs(d-40)>.001) || summary.afterTilt[3])
    throw new Error("Surface walk regression "+JSON.stringify(summary));
  return summary;
}
