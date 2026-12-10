const repair=document.getElementById("repair");
repair.disabled=false;
repair.onchange=async()=>{
 const file=repair.files[0];repair.value="";if(!file||busy||running)return;
 pending("VERIFYING GPU FILE...");repair.disabled=true;
 try{
   const v=await verified(new Uint8Array(await file.arrayBuffer()));
   gpuState("INSTALLING GPU...","#eac96a");await writeStorage(v.b);
   busy=false;await checkGPU();
 }catch(err){unavailable(err)}
 finally{repair.disabled=false}
};
