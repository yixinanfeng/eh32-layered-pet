const sharp=require('sharp'),fs=require('fs'),assert=require('assert');
(async()=>{
for(const n of process.argv.length>2?process.argv.slice(2):['talk','think','laugh','surprised','all']){
 const a=sharp('build/'+n+'.gif',{animated:true}),m=await a.metadata(),span=m.width*m.pageHeight*3
 const raw=await a.removeAlpha().raw().toBuffer()
 assert(m.pages===121&&m.loop===0&&m.delay.reduce((a,b)=>a+b)===4800&&raw.subarray(0,span).equals(raw.subarray(-span)))
 console.log(n,m.pages,span,fs.statSync('build/'+n+'.gif').size)
}
const meta=require('../art/manifest.json')
const avg=meta.clips/meta.names.length
console.log('pack / average timeline bytes',meta.bytes,avg)
})()
