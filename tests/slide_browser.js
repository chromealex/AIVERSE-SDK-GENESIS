// The sliders of the page let go of the mouse (examples/atlas/slide.js), in Chromium: node tests/slide_browser.js. Needs Playwright, so it is run by hand.
const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:800,height:600}});let bad=0;
const ok=(n,x)=>{console.log(x?'ok  ':'BAD ',n);if(!x)bad++;};
await p.goto('file://'+__dirname+'/slide.html');const v=()=>p.evaluate(()=>+document.querySelector('input').value),h=()=>p.evaluate(()=>heard.splice(0)),s=()=>p.evaluate(()=>!!GenesisSlide.held);
const m=p.mouse,drag=async(x,y)=>{await p.evaluate(()=>{document.querySelector('input').value=0;});await m.move(120,120);await m.down();await m.move(208,120,{steps:3});ok('follows',await v()===100);await m.move(x,y,{steps:4});};
for(const [n,x,y] of [['on the track',308,120],['outside it',308,30],['over the scene',308,300]]){await drag(x,y);ok(n+' 200',await v()===200);await m.up();await m.move(400,120,{steps:3});ok(n+': let go',await v()===200&&!await s());const e=await h();ok(n+' events',e.includes('pointerup')&&e.includes('change')&&!e.includes('pointercancel'));}
const cdp=await p.context().newCDPSession(p);
await drag(308,120);await cdp.send('Input.dispatchMouseEvent',{type:'mouseMoved',x:400,y:120,buttons:0});await p.waitForTimeout(50);ok('release never heard: let go',!await s()&&await v()===200);ok(' told',(await h()).includes('pointercancel'));await m.up();
await drag(308,120);await p.evaluate(()=>dispatchEvent(new Event('blur')));ok('another window',!await s());await m.up();
await h();await m.click(308,120);ok('click on a place',await v()===200&&(await h()).includes('click'));await p.keyboard.press('ArrowRight');ok('keys',await v()===201);
await b.close();process.exit(bad?1:0);})();
