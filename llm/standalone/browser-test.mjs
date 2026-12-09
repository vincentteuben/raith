import assert from "node:assert/strict";
import {readFile} from "node:fs/promises";
import {chromium} from "playwright";
import {fileURLToPath,pathToFileURL} from "node:url";
const browser=await chromium.launch({headless:true});
try{
 const context=await browser.newContext({offline:true,viewport:{width:1000,height:700},hasTouch:true});
 const page=await context.newPage();
 const errors=[],network=[];
 page.on("pageerror",error=>errors.push(String(error)));
 page.on("request",request=>{if(/^https?:/.test(request.url()))network.push(request.url());});
 const artifact=name=>pathToFileURL(fileURLToPath(new URL("../../.pio/build/LLM/"+name,import.meta.url))).href;
 await page.goto(artifact("wasm-probe.html"));
 await page.waitForSelector("#result[data-state=pass]");
 assert.match(await page.locator("#result").innerText(),/42/);
 for(const name of ["raith-llm.html","raith-inline.html"]){
 if(name==="raith-llm.html")await page.goto(artifact(name));
 else {await page.goto("about:blank");await page.setContent(await readFile(new URL("../../.pio/build/LLM/"+name,import.meta.url),"utf8"));}
 await page.waitForSelector("#status[data-state=ready]");
 const canvas=page.locator("canvas");
 assert.equal(await canvas.getAttribute("width"),"800");
 assert.equal(await canvas.getAttribute("height"),"480");
 const stats=()=>canvas.evaluate(c=>{
   const d=c.getContext("2d").getImageData(0,0,c.width,c.height).data;
   let ink=0,xsum=0;for(let i=0;i<d.length;i+=4)if(d[i]<80&&d[i+1]<80&&d[i+2]<80){ink++;xsum+=(i/4)%c.width;}
   return {ink,x:ink?xsum/ink:0,white:[...d.slice(0,4)]};
 });
 const first=await stats();assert.ok(first.ink>1000);assert.deepEqual(first.white,[255,255,255,255]);
 await page.waitForTimeout(600);const animated=await stats();assert.notEqual(animated.x,first.x,"crown must animate");
 await canvas.focus();await page.keyboard.down("ArrowRight");await page.waitForTimeout(1000);await page.keyboard.up("ArrowRight");
 const right=await stats();assert.ok(right.x>first.x+10,"keyboard should move crown right");
 const box=await canvas.boundingBox();
 await page.touchscreen.tap(box.x+box.width*.25,box.y+box.height*.5);
 // Touch may be released between frames: hold an actual touch via CDP.
 const cdp=await context.newCDPSession(page);
 await cdp.send("Input.dispatchTouchEvent",{type:"touchStart",touchPoints:[{x:box.x+box.width*.25,y:box.y+box.height*.5}]});
 await page.waitForTimeout(300);
 await cdp.send("Input.dispatchTouchEvent",{type:"touchEnd",touchPoints:[]});
 const left=await stats();assert.ok(left.x<right.x-30,"touch should move crown left");
 assert.deepEqual(network,[]);assert.deepEqual(errors,[]);
 console.log(name+": offline Chromium WASM, crown, animation, keyboard, touch PASS");
 }
}finally{await browser.close();}
