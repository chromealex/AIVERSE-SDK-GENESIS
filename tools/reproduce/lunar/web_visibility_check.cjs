// Exercise the passive overlay without a browser or external assets.
const assert=require("node:assert/strict"),vm=require("node:vm"),fs=require("node:fs");
function element(){
    return {children:[],dataset:{},style:{},classList:{toggle(){},add(){},remove(){}},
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
vm.runInNewContext(fs.readFileSync(__dirname+"/web/markers.js","utf8"),{
    Module,document,canvas,assets:{hardware:{}},track:true,trackRange:1,
    getComputedStyle:()=>({paddingLeft:"0",paddingRight:"0",paddingTop:"0",paddingBottom:"0"}),
    __LUNAR_MARKERS__:sites
});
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
