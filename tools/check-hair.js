// Reconstruct the rear hair center from the face's encoded pose at every time point.
const assert=require('node:assert/strict'),fs=require('fs')
const {names,sprites}=require('../art/manifest.json')
const bytes=fs.readFileSync('art/timeline.bin')
const bank=Object.fromEntries(sprites.map(s=>[s.name,s]))

let maxError=0
for(let clip=0;clip<names.length;clip++){
 const positions=new Set(),body=[]
 for(let i=0;i<120;i++){
  let p=names.length*480+bytes.readUInt32LE(4*(clip*120+i)),count=bytes[p++],cmd={}
  for(let k=0;k<count;k++,p+=10){
   cmd[sprites[bytes[p]].name]=[bytes.readInt16LE(p+1)/64,bytes.readInt16LE(p+3)/64,bytes.readInt16LE(p+5)/8192,bytes[p+7],bytes[p+8],bytes[p+9]]
  }
  body.push(cmd.body)
  positions.add(cmd.back.join('/'))
  for(const key of ['back','hair','cap']){
   const [x,y,r]=cmd.face,[u,v,a]=cmd[key]
   assert.equal(a,r)
   const dx=(bank[key].cx-bank.face.cx)*240/426,dy=(bank[key].cy-bank.face.cy)*240/426
   const err=Math.hypot(x+Math.cos(r)*dx-Math.sin(r)*dy-u,y+Math.sin(r)*dx+Math.cos(r)*dy-v)
   assert(err<.03);maxError=Math.max(maxError,err)
  }
 }
 assert(positions.size>20,names[clip])
 const range=k=>Math.max(...body.map(p=>p[k]))-Math.min(...body.map(p=>p[k]))
 const travel=Math.max(...body.map(([x,y,angle],i)=>{
  const [nx,ny,nr]=body[(i+1)%120]
  return Math.hypot(x-nx,y-ny)+45*Math.abs(nr-angle)
 }))
 assert(range(1)>.12&&range(1)<2.1&&range(0)<1.4&&range(2)<.021)
 assert(travel<.38)
 console.log(names[clip], 'body peak-to-peak px / degrees',range(0).toFixed(3),range(1).toFixed(3),(range(2)*180/Math.PI).toFixed(2),'max step',travel.toFixed(3))
}
console.log(names.length*120+' poses. Largest anchor error: '+maxError.toFixed(4)+' px')
