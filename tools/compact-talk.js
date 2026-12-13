const fs=require('fs'),sharp=require('sharp')
const files=process.argv.length>2?process.argv.slice(2):['talk']
async function compact(name){
 const file='build/gifs/'+name+'.gif'
 const original=fs.readFileSync(file)
 const data=await sharp(original,{animated:true}).gif({interFrameMaxError:10,reuse:true,dither:0,effort:4,keepDuplicateFrames:true}).toBuffer()
 if(data.length<original.length)fs.writeFileSync(file,data)
}
Promise.all(files.map(compact)).catch(error=>{console.error(error);process.exitCode=1})
