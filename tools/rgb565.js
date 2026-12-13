const fs=require('fs'),name=process.argv[2],data=fs.readFileSync(name+'.raw')
const rgb=Buffer.alloc(data.length/2*3)
const frameOffset=name.endsWith('happy')?24:name.endsWith('thinking')?39:0
for(let i=0,j=0;i<data.length;i+=2){
 const z=data.readUInt16LE((i+frameOffset*115200)%data.length),r=z>>11,g=(z>>5)&63,b=z&31
 rgb[j++]=(r<<3)|(r>>2);rgb[j++]=(g<<2)|(g>>4);rgb[j++]=(b<<3)|(b>>2)
}
fs.writeFileSync(name+'.rgb',rgb)
