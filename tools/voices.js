// One speech gesture can be applied to any expression. All tracks share the same mouth pivot.
// Key format: frame at 25 Hz, opening (0..8), horizontal scale (128 = 1x).
const upbeat=[
 [0,0,128],[2,1,124],[5,7,133],[8,3,128],[11,6,122],[14,0,116],
 [17,5,113],[20,3,102],[24,8,135],[27,5,132],[31,0,129],[35,0,128],
 [38,4,122],[42,7,137],[46,1,128],[49,5,126],[52,2,108],[55,6,115],
 [59,2,125],[63,7,138],[67,1,125],[70,4,121],[73,0,128],[78,0,128],
 [82,7,125],[85,3,116],[88,5,100],[92,1,120],[95,6,136],[98,3,123],
 [101,5,119],[104,2,116],[108,8,132],[112,5,133],[116,0,128],[120,0,128]
]
const measured=[
 [0,0,128],[4,0,128],[8,4,101],[13,3,97],[17,0,118],[28,0,128],
 [32,4,116],[35,2,123],[39,7,142],[43,1,120],[46,3,109],[49,0,113],
 [54,5,136],[57,2,122],[61,6,127],[65,0,124],[77,0,128],
 [81,4,120],[84,1,114],[88,6,109],[91,2,124],[95,5,133],[99,0,118],
 [102,2,110],[106,6,125],[110,3,129],[114,0,128],[120,0,128]
]
function sample(keys,f){
 const j=keys.findIndex(k=>k[0]>f),a=keys[j-1],b=keys[j]
 let t=(f-a[0])/(b[0]-a[0]);t=t*t*(3-2*t)
 return [1,2].map(i=>Math.round(a[i]+(b[i]-a[i])*t))
}
module.exports=function voices(dict,names,frame){
 const source=Array.from({length:120},(_,t)=>{
   const cmd=frame(9,t/25,dict).find(c=>c[0]>=dict.talk0.id&&c[0]<=dict.talk8.id)
   return [cmd[0]-dict.talk0.id,cmd[4]]
 })
 const tracks=[source, ...[upbeat,measured].map(keys=>Array.from({length:120},(_,i)=>sample(keys,i)))]
 const a=dict.talk0.id,b=dict.round0.id,c=dict.down0.id
 // Sprite bank, speech track, width and height in Q7
 const profiles=[
  [a,0,128,128],[a,1,158,154],[a,1,124,117],[b,2,104,119],[b,0,121,145],
  [b,2,109,107],[c,2,115,117],[c,1,128,120],[a,1,129,123],[a,0,128,128],
  [dict.timid0.id,2,124,104],[a,1,143,148],[dict.purse0.id,0,128,110],[dict.grin0.id,1,118,115],[dict.tremble0.id,2,124,110],
  [dict.deadpan0.id,2,128,108],[c,0,128,90],[dict.tremble0.id,1,145,137],[a,1,135,127],[b,2,108,104],
  [b,2,109,107],[b,2,125,135],[b,2,105,108],[b,2,104,108],[b,2,108,104],
  [b,2,111,114],[a,1,133,127]
 ]
 if(profiles.length!==names.length)throw Error('Add a voice profile for each new expression')
 const dx=(dict.talk0.cx-dict.face.cx)*240/426,dy=(dict.talk0.cy-dict.face.cy)*240/426
 return {profiles,tracks,face:dict.face.id,rest:b,dx,dy}
}
