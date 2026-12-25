// Run one STRATA import at a time after the first frame. The worker shares
// compiled code with the renderer, never its heap or WebGL context.
(()=>{
  function openDb(){
    return new Promise((resolve,reject)=>{
      const req=indexedDB.open('genesis-lunar-strata',1);
      req.onupgradeneeded=()=>{
        for(const store of ['manifest','pages','usage'])req.result.createObjectStore(store);
      };
      req.onsuccess=()=>resolve(req.result);
      req.onerror=()=>reject(req.error);
    });
  }
  function cookWorker(openDb) {
    self.onmessage=async({data:{job,code,script}})=>{
      const {key,tag}=job;
      const fail=e=>postMessage({tag,error:String(e)});
      try {
        const db=await openDb();
        self.Module={
          noInitialRun:true,
          getPreloadedPackage:(_,size)=>new ArrayBuffer(size),
          instantiateWasm(imports,receive) {
            receive(new WebAssembly.Instance(code,imports),code);
            return {};
          },
          savePages(data,payload,offsets){
            // IDB clones each complete sibling group before returning from put.
            // Publish roots only once every page has committed.
            const tx=db.transaction(['manifest','pages','usage'],'readwrite');
            const pages=tx.objectStore('pages'),manifest=tx.objectStore('manifest'),usage=tx.objectStore('usage');
            tx.onabort=()=>fail(tx.error);
            tx.oncomplete=()=>postMessage({tag,data,hit:false},[data.buffer]);
            try{
              for(let i=0;i<offsets.length-1;i++)if(offsets[i]<offsets[i+1])
                pages.put(payload.slice(offsets[i],offsets[i+1]),[key,i]);
              manifest.put(data,key);
              usage.put(Date.now(),key);
              const req=usage.openCursor(),entries=[];
              req.onsuccess=()=>{
                const cursor=req.result;
                if(cursor){entries.push([cursor.key,cursor.value]);cursor.continue();return}
                let count=entries.length;
                for(const [old] of entries.sort((a,b)=>a[1]-b[1])){
                  if(count<=8)break;
                  if(old===key||job.keep.includes(old))continue;
                  manifest.delete(old);usage.delete(old);
                  pages.delete(IDBKeyRange.bound([old,0],[old,0xffffffff]));
                  count--;
                }
              };
            }catch(e){tx.abort();throw e}
          },
          onRuntimeInitialized(){
            try{
              let saved=false;
              const save=Module.savePages;
              Module.savePages=(...args)=>{save(...args);saved=true};
              // The worker retains job metadata for cache eviction, but
              // _lunarCook drops the source payload after copying to WASM.
              Module.job={v:job.v,i:job.i};
              job.v=job.i=null;
              Module._lunarCook(tag,job.nv,job.ni,job.nm,job.material);
              if(!saved)fail('STRATA cooking failed');
            }catch(e){fail(e)}
          }
        };
        importScripts(script);
      }catch(e){fail(e)}
    };
  }
  const jobs=new Map();
  let dbPromise;
  function publish(){
    Module.canvas.dataset.strataPages=JSON.stringify(Object.fromEntries(
      Array.from(jobs.values(),({stat})=>[stat.name,stat])));
  }
  Module.faultPages=(tag,error)=>{
    const entry=jobs.get(tag);
    if(!entry)return;
    Module.strataWake=true;
    entry.stat.faults++;
    entry.stat.ready=false;
    entry.failed=true;
    entry.source=false;
    entry.ready.clear();
    console.warn('STRATA indexed fallback',tag,error);
    publish();
  };
  Module.reportPages=(tag,residentPages,residentNodes,activeBytes,budgetBytes,pinnedBytes,repacks)=>{
    const s=jobs.get(tag).stat;
    Object.assign(s,{residentPages,residentNodes,activeBytes,budgetBytes,pinnedBytes,repacks,ready:true});
    publish();
  };
  Module.demandPages=(tag,ids)=>{
    const entry=jobs.get(tag);
    if(!entry||entry.failed)return;
    const {pending,ready,broken,stat}=entry;
    entry.wanted=new Set(ids);
    for(const id of ready.keys())if(!entry.wanted.has(id))ready.delete(id);
    const batch=[];
    for(const id of ids){
      if(pending.size>=128)break;
      if(pending.has(id)||ready.has(id)||broken.has(id))continue;
      pending.add(id);batch.push(id);
    }
    if(!batch.length)return;
    stat.pending=pending.size;
    (dbPromise??=openDb()).then(db=>{
      if(!jobs.has(tag))return;
      const tx=db.transaction('pages');
      entry.reads.add(tx);
      tx.oncomplete=()=>entry.reads.delete(tx);
      for(const id of batch){
        const req=tx.objectStore('pages').get([stat.key,id]);
        req.onsuccess=()=>{
          if(entry.failed)return;
          Module.strataWake=true;
          pending.delete(id);stat.pending=pending.size;
          const page=req.result;
          if(page instanceof Uint32Array){
            stat.pageReads++;stat.readBytes+=page.byteLength;
            if(entry.wanted.has(id))ready.set(id,page);
          }else{broken.add(id);stat.faults++}
        };
      }
      tx.onabort=()=>{
        Module.strataWake=true;
        entry.reads.delete(tx);
        for(const id of batch)if(pending.delete(id)){broken.add(id);stat.faults++}
        stat.pending=pending.size;
      };
    }).catch(e=>{pending.clear();stat.pending=0;entry.failed=true;stat.faults++;console.warn('STRATA read',e)});
  };
  Module.takePage=(tag,id,n)=>{
    const {ready,broken,stat}=jobs.get(tag);
    const page=ready.get(id);
    if(!page)return;
    ready.delete(id);
    if(page.length===n)return page;
    broken.add(id);stat.faults++;
  };
  let pending=[],current=null,worker=null,script=null,stopped=false;
  // Coalesce wakeups even if the canvas is backgrounded with a result
  // pending. A superseded patch never needs a second copy of its mesh.
  let timer=0;
  function schedule(ms=0){
    if(timer||stopped||current||!pending.length)return;
    timer=setTimeout(()=>{timer=0;next()},ms);
  }
  async function next() {
    if(stopped||current||!pending.length)return;
    if(Module.strataResult){schedule(32);return}
    const wait=pending[0].after-performance.now();
    if(wait>0){schedule(Math.ceil(wait));return}
    const job=current=pending.shift();
    try {
      // Check the small directory before spawning a WASM instance or
      // materializing source bytes. The cook still publishes atomically.
      const db=await (dbPromise??=openDb());
      if(job!==current)return;
      const hit=await new Promise((resolve,reject)=>{
        const tx=db.transaction(['manifest','usage'],'readwrite');
        const req=tx.objectStore('manifest').get(job.key);
        req.onsuccess=()=>{if(req.result)tx.objectStore('usage').put(Date.now(),job.key)};
        tx.oncomplete=()=>resolve(req.result);
        tx.onabort=()=>reject(tx.error);
      });
      if(job!==current)return;
      if(hit){
        const entry=jobs.get(job.tag);
        entry.source=false;
        entry.stat.cacheHit=true;
        Module.strataResult={tag:job.tag,data:hit,hit:true};
        finish(job);
        return;
      }
      script??=fetch(assets.script.path,{integrity:assets.script.integrity}).then(async res=>{
        if(!res.ok)throw Error('STRATA runtime unavailable');
        return URL.createObjectURL(new Blob([await res.arrayBuffer()],{type:'text/javascript'}));
      });
      const [code,url]=await Promise.all([wasm,script]);
      if(job!==current)return;
      const src=URL.createObjectURL(new Blob(['('+cookWorker.toString()+')('+openDb.toString()+')'],{type:'text/javascript'}));
      try { worker=new Worker(src); } finally { URL.revokeObjectURL(src); }
      worker.onerror=e=>{Module.faultPages(job.tag,e.message);finish(job)};
      worker.onmessage=({data})=>{
        if(job!==current)return;
        if(data.data){jobs.get(job.tag).stat.cacheHit=data.hit;Module.strataResult=data}
        else Module.faultPages(job.tag,data.error);
        finish(job);
      };
      job.keep=Array.from(jobs.values(),j=>j.stat.key);
      const {snapshot,...meta}=job;
      const {v,i}=snapshot();
      jobs.get(job.tag).source=false;
      Module.strataWake=true;
      worker.postMessage({code,script:url,job:{...meta,v,i}},[v.buffer,i.buffer]);
    } catch(e) {Module.faultPages(job.tag,e);finish(job)}
  }
  function finish(job){
    if(job!==current)return;
    worker?.terminate();worker=current=null;
    schedule();
  }
  Module.strataNeedsSource=tag=>!!jobs.get(tag)?.source;
  Module.cookStrata=job=>{
    job.after=performance.now()+(job.name==='ground'?300:0);
    const stat={name:job.name,key:job.key,cacheHit:false,ready:false,pending:0,pageReads:0,readBytes:0,faults:0};
    jobs.set(job.tag,{stat,source:true,reads:new Set(),ready:new Map(),pending:new Set(),broken:new Set()});
    publish();
    pending.push(job);
    requestAnimationFrame(()=>schedule());
  };
  Module.cancelStrata=tag=>{
    const entry=jobs.get(tag);
    if(entry){
      entry.failed=true;
      entry.ready.clear();
      for(const tx of entry.reads)try{tx.abort()}catch{}
    }
    jobs.delete(tag);publish();
    pending=pending.filter(job=>job.tag!==tag);
    if(current?.tag===tag)finish(current);
    if(Module.strataResult?.tag===tag)Module.strataResult=null;
  };
  Module.stopStrata=()=>{
    stopped=true;clearTimeout(timer);
    for(const tag of jobs.keys())Module.cancelStrata(tag);
    pending=[];worker?.terminate();worker=current=null;
    Module.strataResult=null;
    script?.then(url=>URL.revokeObjectURL(url),()=>{});
  };
})();
