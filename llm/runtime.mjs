// RAITH LLM v1: trusted local applications, no eval or dynamic code injection.
export const Keys=Object.freeze({LEFT:1,RIGHT:2,UP:4,DOWN:8,A:16,B:32});
export function rgb(r,g,b){return ((r&248)<<8)|((g&252)<<3)|(b>>3);}
export async function createRaith(canvas,{graphics=false,wasmBytes=null,graphicsFactory=null}={}){
    let api,heap;
    if(graphics){
        const create=graphicsFactory||(await import(/* @vite-ignore */ new URL("./graphics.mjs",import.meta.url).href)).default;
        const module=await create();
        api=new Proxy({}, {get:(_,key)=>module["_"+key]});
        heap=()=>module.HEAPU8;
    }else{
        let bytes=wasmBytes;
        if(!bytes){
            const response=await fetch(new URL(/* @vite-ignore */ "./raith.wasm",import.meta.url));
            if(!response.ok)throw Error("RAITH WASM HTTP "+response.status);
            bytes=await response.arrayBuffer();
        }
        const {instance}=await WebAssembly.instantiate(bytes,{});
        api=instance.exports;api.__wasm_call_ctors();
        heap=()=>new Uint8Array(api.memory.buffer);
    }
    if(api.llm_version()!==1)throw Error("Unsupported RAITH ABI");
    const width=api.llm_width(),height=api.llm_height();
    canvas.width=width;canvas.height=height;canvas.tabIndex=0;
    const ctx=canvas.getContext("2d",{alpha:false}),image=ctx.createImageData(width,height);
    let keys=0;
    const keyMap={ArrowLeft:1,ArrowRight:2,ArrowUp:4,ArrowDown:8,Space:16,Enter:32};
    function key(event,down){
        const mask=keyMap[event.code];if(!mask)return;
        event.preventDefault();keys=down?keys|mask:keys&~mask;api.llm_keys(keys);
    }
    const down=e=>key(e,true),up=e=>key(e,false);
    const reset=()=>{keys=0;api.llm_reset_input();};
    canvas.addEventListener("keydown",down);canvas.addEventListener("keyup",up);
    canvas.addEventListener("blur",reset);
    function pointer(e){
        if(e.type==="pointerdown"){canvas.focus();canvas.setPointerCapture(e.pointerId);}
        if(e.type==="pointermove"&&!canvas.hasPointerCapture(e.pointerId))return;
        const r=canvas.getBoundingClientRect();
        api.llm_pointer(e.pointerId,Math.floor((e.clientX-r.left)*width/r.width),
          Math.floor((e.clientY-r.top)*height/r.height),+(e.type==="pointerdown"||e.type==="pointermove"));
    }
    const pointerEvents=["pointerdown","pointermove","pointerup","pointercancel","lostpointercapture"];
    for(const event of pointerEvents)canvas.addEventListener(event,pointer);
    function stringCall(fn,value,...args){
        if(!graphics)throw Error("Build the optional graphics runtime first");
        const bytes=new TextEncoder().encode(value);
        if(bytes.length>=api.llm_input_capacity())throw RangeError("String too large");
        heap().set(bytes,api.llm_input());
        return fn(...args,bytes.length);
    }
    let animation=0;
    const gpu={
        width,height,graphics,
        clear:c=>api.llm_clear(c),
        pixel:(x,y,c)=>api.llm_pixel(x,y,c),
        readPixel:(x,y)=>api.llm_get_pixel(x,y),
        rect:(x,y,w,h,c)=>api.llm_rect(x,y,w,h,c),
        line:(...args)=>{if(!graphics)throw Error("Graphics build required");api.llm_line(...args);},
        circle:(...args)=>{if(!graphics)throw Error("Graphics build required");api.llm_circle(...args);},
        bitmapText:(x,y,s,scale,c)=>stringCall(api.llm_bitmap_text,s,x,y,scale,c),
        vectorText:(x,y,s,size,c)=>stringCall(api.llm_vector_text,s,x,y,size,c),
        svg:s=>stringCall(api.llm_svg,s),
        keys:()=>api.llm_key_state(),
        contacts:()=>Array.from({length:api.llm_contact_count()},(_,i)=>({id:api.llm_contact(i,0),x:api.llm_contact(i,1),y:api.llm_contact(i,2)})),
        present(){
            const b=heap(),offset=api.llm_pixels(),out=image.data;
            for(let i=0;i<width*height;i++){
                const c=(b[offset+2*i]<<8)|b[offset+2*i+1],p=4*i;
                out[p]=((c>>11)&31)*255/31;out[p+1]=((c>>5)&63)*255/63;out[p+2]=(c&31)*255/31;out[p+3]=255;
            }
            ctx.putImageData(image,0,0);
        },
        run(app){
            cancelAnimationFrame(animation);
            let last=performance.now();
            app.init?.(gpu);
            function frame(now){const dt=Math.min(.1,(now-last)/1000);last=now;app.frame(gpu,dt,now/1000);gpu.present();animation=requestAnimationFrame(frame);}
            animation=requestAnimationFrame(frame);
        },
        stop(){cancelAnimationFrame(animation);reset();},
        dispose(){gpu.stop();canvas.removeEventListener("keydown",down);canvas.removeEventListener("keyup",up);canvas.removeEventListener("blur",reset);for(const event of pointerEvents)canvas.removeEventListener(event,pointer);}
    };
    return Object.freeze(gpu);
}
