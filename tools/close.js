const fs=require('fs'),assert=require('assert'),sharp=require('sharp'),path=require('path')
const src="build/gifs",dst="build"
const paths=process.argv.length>2?process.argv.slice(2).map(n=>n+'.gif'):['talk.gif','think.gif','laugh.gif','surprised.gif','all.gif']
function parse(buf){
 let p=13, desc=[]
 if(buf[10]&128)p+=3*(2<<(buf[10]&7))
 const skip=()=>{while(buf[p])p+=buf[p]+1;p++}
 let gce=null
 while(p<buf.length){
  let kind=buf[p]
  if(kind===59)break
  if(kind===33){if(buf[p+1]===249)gce=p;p+=2;skip();continue}
  assert(kind===44 && gce!==null)
  let f={start:gce,delay:buf.readUInt16LE(gce+4),disp:(buf[gce+3]>>2)&7,trans:buf[gce+3]&1,box:[1,3,5,7].map(i=>buf.readUInt16LE(p+i))}
  p+=10+((buf[p+9]&128)?3*(2<<(buf[p+9]&7)):0)
  p++;skip();f.end=p;desc.push(f);gce=null
 }
 assert.equal(buf[p],59);return {desc,p}
}
function processGif(name){
 const buf=fs.readFileSync(src+'/'+name)
 const {desc,p}=parse(buf),start=desc[0]
 const width=buf.readUInt16LE(6),height=buf.readUInt16LE(8)
 assert.deepStrictEqual(start.box,[0,0,width,height]);assert(start.delay>=4)
 const first=buf.subarray(start.start,start.end),last=Buffer.from(first)
 const part=Math.floor(start.delay/2)
 last.writeUInt16LE(part,4);buf.writeUInt16LE(start.delay-part,start.start+4)
 const out=Buffer.concat([buf.subarray(0,p),last,buf.subarray(p)])
 const file=dst+'/'+name;fs.mkdirSync(path.dirname(file),{recursive:true});fs.writeFileSync(file,out)
 return {name,n:desc.length,size:start.box.slice(2),delay:start.delay,trans:start.trans}
}
const result=paths.map(processGif)
console.log(result.length,[...new Set(result.map(r=>[r.size[0],r.n,r.delay,r.trans].join('/')))])
