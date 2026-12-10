// Explicit user-installed runtime; no network or host-specific APIs.
const EXPECTED={schema:1,abi:1,kind:"crown",bytes:__BYTES__,fnv1a32:"__FNV_HEX__",sha256:"__SHA256__"};
const DB="RAITH_GPU", STORE="runtime", KEY="crown-abi1:"+EXPECTED.sha256;
function openStorage(write=false){
 return new Promise((ok,fail)=>{
   const r=indexedDB.open(DB,1);let absent=false,blocked=false;
   r.onupgradeneeded=()=>{if(!write){absent=true;r.transaction.abort();return;}if(!r.result.objectStoreNames.contains(STORE))r.result.createObjectStore(STORE)};
   r.onsuccess=()=>{if(blocked)r.result.close();else ok(r.result)};
   r.onerror=()=>fail(absent?Error("GPU database not installed"):r.error||Error("Storage unavailable"));
   r.onblocked=()=>{blocked=true;fail(Error("Storage blocked; close other GPU sessions and retry"))};
 });
}
async function verified(data){
 const b=new Uint8Array(data);
 let hash=2166136261;for(const x of b)hash=Math.imul(hash^x,16777619)>>>0;
 if(b.length!==EXPECTED.bytes||hash.toString(16).padStart(8,"0")!==EXPECTED.fnv1a32)throw Error("Runtime integrity mismatch");
 let integrity="FNV-1a";
 if(globalThis.crypto?.subtle){
   const digest=Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256",b)),x=>x.toString(16).padStart(2,"0")).join("");
   if(digest!==EXPECTED.sha256)throw Error("SHA-256 mismatch");
   integrity="SHA-256 + FNV-1a";
 }
 const m=new WebAssembly.Module(b);
 if(WebAssembly.Module.imports(m).length)throw Error("Unexpected imports");
 const e=new WebAssembly.Instance(m,{}).exports;e.__wasm_call_ctors();
 if(e.llm_version()!==1||e.llm_width()!==800||e.llm_height()!==480||typeof e.llm_crown!=="function"||typeof e.llm_rasta_line!=="function"||typeof e.llm_input!=="function"||typeof e.llm_input_capacity!=="function"||typeof e.llm_bitmap_text!=="function"||typeof e.llm_vector_text!=="function"||e.llm_input_capacity()!==1025)throw Error("Crown ABI mismatch");
 return {b,e,integrity};
}
async function readStorage(){
 const db=await openStorage();
 try{
   const record=await new Promise((ok,fail)=>{const tx=db.transaction(STORE,"readonly"),r=tx.objectStore(STORE).get(KEY);r.onsuccess=()=>ok(r.result);r.onerror=()=>fail(r.error);tx.onabort=()=>fail(tx.error||Error("Read aborted"))});
   if(!record)throw Error("GPU runtime not installed: expected Crown ABI 1 version missing");
   for(const k of Object.keys(EXPECTED))if(record.manifest?.[k]!==EXPECTED[k])throw Error("Stored manifest mismatch: "+k);
   return await verified(record.bytes);
 }finally{db.close()}
}
async function writeStorage(b){
 const db=await openStorage(true);
 try{await new Promise((ok,fail)=>{const tx=db.transaction(STORE,"readwrite");tx.oncomplete=()=>ok();tx.onerror=tx.onabort=()=>fail(tx.error||Error("Write aborted"));tx.objectStore(STORE).put({manifest:EXPECTED,bytes:b},KEY)})}
 finally{db.close()}
}
