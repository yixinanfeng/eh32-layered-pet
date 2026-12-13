const fs=require('fs'),sharp=require('sharp')
const frames=Array.from({length:10},(_,i)=>fs.readFileSync('build/'+String(i+1).padStart(2,'0')+'.raw'))
function rgb(m,n){
 let a=frames[m],out=Buffer.alloc(57600*3)
 for(let j=0;j<57600;j++){
  let z=a.readUInt16LE((57600*n+j)*2),r=z>>11,g=(z>>5)&63,b=z&31
  out[j*3]=(r<<3)|(r>>2);out[j*3+1]=(g<<2)|(g>>4);out[j*3+2]=(b<<3)|(b>>2)
 }
 return out
}
const talk=fs.openSync('build/talk.rgb','w')
const surprised=fs.openSync('build/surprised.rgb','w')
const laugh=fs.openSync('build/laugh.rgb','w')
const offsets=[0,1,0,8,9,0,4,19,3],f=fs.openSync('build/all.rgb','w'),g=fs.openSync('build/think.rgb','w')
for(let t=0;t<120;t++){
 fs.writeSync(talk,rgb(9,(t+12)%120))
 let board=Buffer.alloc(720*720*3)
 for(let m=0;m<9;m++){
  let pic=rgb(m,(t+offsets[m])%120)
  if(m===5)fs.writeSync(g,pic)
  if(m===4)fs.writeSync(surprised,pic)
  if(m===1)fs.writeSync(laugh,pic)
  for(let y=0;y<240;y++)pic.copy(board,((Math.floor(m/3)*240+y)*720+(m%3)*240)*3,y*720,y*720+720)
 }
 if(!t||t===50)sharp(board,{raw:{width:720,height:720,channels:3}}).png().toFile('build/sheet'+t+'.png')
 fs.writeSync(f,board)
}
fs.closeSync(talk);fs.closeSync(surprised);fs.closeSync(laugh);fs.closeSync(g);fs.closeSync(f)
