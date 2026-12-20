// Exercise the passive overlay without a browser or external assets.
const assert=require("node:assert/strict"),vm=require("node:vm"),fs=require("node:fs");
function element(){
    return {children:[],dataset:{},style:{},querySelector(){return null},append(...els){this.children.push(...els)},classList:{contains(){return false},toggle(){},add(){},remove(){}},
        appendChild(el){this.children.push(el);return el},
        replaceChildren(...els){this.children=els},
        get lastChild(){return {remove:()=>this.children.pop()}},
        offsetWidth:80,offsetHeight:40};
}
const markers=element(),markerList=element(),guide=element(),Module={};
const canvas={width:600,height:400,clientWidth:600,clientHeight:400,dataset:{}};
const document={getElementById:id=>({markers,markerList,guide})[id],
    documentElement:element(),createElement:element,querySelector:element};
const sites=["first","second"].map(id=>[id,id,0,0,false,"impact",0,0]);
const ctx={
    Module,document,canvas,assets:{hardware:{}},track:true,trackRange:1,
    getComputedStyle:()=>({paddingLeft:"0",paddingRight:"0",paddingTop:"0",paddingBottom:"0"}),
    __LUNAR_MARKERS__:sites
};
vm.runInNewContext(fs.readFileSync(__dirname+"/web/markers.js","utf8"),ctx);
const project=(altitude,visible)=>Module.projectSites(0,0,0,Math.PI/2,1,0,altitude,0,
    1737400,altitude,1,0,true,visible);
project(10,()=>true);
assert.equal(markers.children[0].textContent,2);
assert.equal(guide.dataset.site,"first");
assert.equal(Module.siteAt(300,200,true),-2);
project(9,i=>i===1);
assert.equal(markerList.hidden,true);
assert.equal(guide.hidden,true);
assert.equal(markers.children[0].dataset.site,"second");
assert.equal(markers.children[0].textContent,"");
assert.equal(Module.siteAt(300,200,true),1);
project(8,()=>false);
assert.equal(markers.children.length,0);
assert.equal(Module.siteAt(300,200,true),-1);
project(7,()=>true);
assert.equal(guide.hidden,false);

const feed={start:0,lro:[[179,0,1800],[-179,0,1800],[-177,0,1800]]};
assert(ctx.lroPosition(feed,30)[0]<-1799);
assert(ctx.lroPosition(feed,130)[1]<ctx.lroPosition(feed,120)[1]);
assert.equal(ctx.lroPosition(feed,151),null);
assert.equal(ctx.lroPosition(feed,-1),null);
const view=[0,0,0,Math.PI/2,1,0,4200000,0,1737400,4200000];
assert.equal(ctx.projectLro([-1800,0,0],view),null);
assert(Math.abs(ctx.projectLro([1800,0,0],view)[0]-300)<.001);
sites[0][13]="inactive";
sites[1][13]="failed";
project(6,()=>true);
assert.equal(markers.children[0].dataset.life,"mixed");
project(5,i=>i===1);
assert.equal(markers.children[0].dataset.life,"failed");
