// BEGIN APPLICATION
const app={
 init(gpu){
  gpu.clear(gpu.rgb(6,15,32));
  if(gpu.vectorText(115,188,"Hello",115,0xffffffff))throw Error("KEHMRA text failed");
  if(gpu.vectorText(65,345,"World!",115,0x55eeffff))throw Error("KEHMRA text failed");
  if(gpu.bitmapText(282,421,"RAITH + KEHMRA + RASTA",2,0xa0bdd8ff))throw Error("RASTA text failed");
 },
 frame(){},
 status(){return "HELLO WORLD | KEHMRA vector font + RASTA system font"}
};
// END APPLICATION
