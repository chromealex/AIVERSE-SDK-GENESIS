// Playwright CLI. Start with the interactive lunar demo open.
// Process RSS and GPU allocations must be measured independently.
async page=>{
  await page.waitForFunction(()=>document.querySelector("canvas")?.dataset.wasmBytes>0,null,{timeout:60000});
  const timeout=45000;
  const rows=[];
  const measure=async(label)=>{
    const row=await page.evaluate(()=>{
      const d=document.querySelector("canvas").dataset, p=JSON.parse(d.strataPages);
      return [Math.round(Date.now()/1000),JSON.parse(d.pose)[2],d.macro,+d.wasmBytes,performance.memory?.usedJSHeapSize,
        p.ground?.activeBytes,p.globe?.activeBytes,JSON.parse(d.orbitTiles).loaded.length];
    });
    rows.push([label,...row]);
    if(row[3]>1200*1048576||row[4]>900*1048576)throw Error("Memory guard");
  };
  const stop=async(key,d,label)=>{
    await page.keyboard.press(key,{delay:150});
    await page.waitForFunction(target=>Math.abs(JSON.parse(document.querySelector("canvas").dataset.pose)[2]/target-1)<.000001,d,{timeout});
    await page.waitForTimeout(1400);
    await measure(label);
    if (+rows.at(-1)[2]!==d && Math.abs(rows.at(-1)[2]/d-1)>.00001) throw Error("Distance drift");
    if (+rows.at(-1)[3] !== (d===.02?3:0)) throw Error("Missing zoom stop");
  };
  await stop("Home",4200000,"home");
  for(let i=1;i<=4;i++){
    await stop("0",.02,"in"+i);
    await stop("1",4200000,"out"+i);
    if(i>1&&rows.at(-1)[4]-rows[2][4]>300*1048576)throw Error("JS heap growth");
  }
  return rows;
}
