// Run after make sequence. Compare the browser's entire RGB565 output to native C.
const fs=require('fs'),assert=require('assert')
const wasm=new WebAssembly.Module(fs.readFileSync('web/engine.wasm'))
const e=new WebAssembly.Instance(wasm,{wasi_snapshot_preview1:{random_get:(p,n)=>{
  crypto.getRandomValues(new Uint8Array(e.memory.buffer,p,n));return 0
}}}).exports
e._initialize()
assert.equal(e.init(),0)
const ref=fs.readFileSync('build/sequence.raw')
let total=0
for(let f=0;f<120;f++){
 const count=e.render(9,9,f*40,0,63,-1,1,1)
 assert(count>=0)
 total+=count
 const r=Buffer.from(e.memory.buffer,e.pixels(),115200)
 assert(r.equals(ref.subarray(f*115200,(f+1)*115200)),'frame '+f)
}
console.log('Wasm matches native 120-frame sequence, '+total+' pixels sent')
