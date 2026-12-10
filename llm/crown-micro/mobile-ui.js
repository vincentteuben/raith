const repair=document.getElementById("repair");
repair.onclick=async()=>{
 if(busy||running||repair.disabled)return;
 pending("DECODING GPU...");
 try{
   const packed=Uint8Array.from(atob("__PACKED64__"),x=>x.charCodeAt(0));
   const b=new Uint8Array(await new Response(new Blob([packed]).stream().pipeThrough(new DecompressionStream("gzip"))).arrayBuffer());
   gpuState("VERIFYING GPU...","#eac96a");
   const v=await verified(b);
   gpuState("INSTALLING GPU...","#eac96a");
   await writeStorage(v.b);
   busy=false;await checkGPU();
 }catch(err){unavailable(err)}
};
