// Timelines use the 426 unit drawing grid. Local sprites follow the head unless marked fixed.
const names=['微笑','大笑','心动','犯困','惊讶','思考','委屈','生气','眨眼','说话','害羞','星星眼','嘟嘴','偷笑','感动','无语','嫌弃','害怕','馋嘴','聆听','东张西望','打哈欠','慢慢入睡','熟睡','看书查资料','有点疑惑','找到答案']
const clamp=x=>Math.max(0,Math.min(x,1))
const sm=q=>(q=clamp(q),q*q*(3-2*q))
const step=(t,l,r)=>sm((t-l)/(r-l))
function ease(t,l,r){const q=clamp((t-l)/(r-l));return q*q*q*(10+q*(-15+6*q))}
// Three short phrases and an easy smile between them. Keys are 25 Hz frame numbers,
// jaw opening (0..8), and width relative to the default mouth.
const syllables=[
 [0,0,1],[3,0,1],[6,5,.97],[9,2,.89],[12,7,1],[16,1,.88],[19,4,.69],[22,2,.73],
 [26,6,1.05],[31,0,1],[36,0,1],[40,6,.82],[43,2,.8],[47,8,1.05],[51,1,1],
 [54,5,1.09],[57,2,.94],[60,4,.72],[64,0,.93],[67,6,.96],[72,2,1.06],[76,0,1],
 [82,0,1],[85,4,.85],[88,2,.76],[92,7,.76],[95,2,.94],[98,5,1.08],[102,0,.92],
 [105,3,.81],[109,6,1],[114,0,1],[120,0,1]
]
function speech(t){
 const f=t*25
 for(let i=1;i<syllables.length;i++){
  const [a,h,w]=syllables[i-1],[z,r,k]=syllables[i]
  if(f<=z){
   const p=step(f,a,z)
   return [Math.round(h+(r-h)*p),w+(k-w)*p]
  }
 }
 return [0,1]
}
function pose(m,t){
 const {sin,cos,PI}=Math,ph=t*2*PI/4.8,u=sin(ph),v=sin(2*ph),w=sin(4*ph)
 const span=(l,h,j,r)=>ease(t,l,h)*(1-ease(t,j,r))
 const blink=a=>step(t,a,a+.16)*(1-step(t,a+.2,a+.43))
 const air=sin(2*ph-.32),lag=sin(2*ph-.84)
 let glance=-5.8*span(.28,.77,1.87,2.53)+6.6*span(2.05,2.63,3.55,4.16)
 let lift=span(.2,.83,3.58,4.27),turn=-span(.32,1.45,1.7,2.94)+.85*span(1.98,3.23,3.39,4.77)
 let b=blink(1.84)+blink(3.87),tilt=.036*turn+.0045*sin(ph-.5)
 let x=1.3*turn,y=1.82*air-.95*lift+.65*b
 const k=.5+.5*sin(6*ph+.6),q=span(.12,.36,.43,1.06)+span(2.24,2.5,2.57,3.12)
 const swell=span(.26,.63,1.4,1.87)+span(2.53,2.96,3.6,4.13)
 if(m!==5){
  glance=m===0?glance*.77:0;lift=0;turn=.56*u;tilt=.024*u;x=2*u;y=2.5*air
  b=blink(1.44)+blink(3.58)
 }
 const yawn=span(.42,1.84,2.43,3.78)
 const doze=ease(t,.48,4.43)
 switch(m){
 case 25:{
  const lean=span(.08,.68,2.05,2.78)+.65*span(2.85,3.38,3.97,4.75)
  turn=lean;tilt=-.137*lean+.008*u;x=-6*lean;y=-4+air-3*lean
  lift=lean;glance=6*lean;b=blink(.13)+blink(2.39)
  break
 }
 case 26:{
  const rise=span(.04,.49,1.33,2.08)+.55*span(2.35,2.7,3.6,4.35)
  tilt=.022*u;x=1.5*v;y=-4-9*rise+air+4*span(.79,1.04,1.16,1.5)
  lift=.3*rise;b=blink(.03)+blink(2.16)
  break
 }
 case 24:{
  const a=t%2.4
  const scan=step(a,.05,.68)-step(a,.69,.86)+step(a,.9,1.48)-step(a,1.66,2.19)
  glance=4*scan-2
  turn=2*step(a,.22,1.45)-2*step(a,1.67,2.35)-1
  tilt=.043*turn+.008*u;x=4*turn;y=-4+2*air-4*sin(PI*step(a,1.32,2.28))
  b=blink(1.62)+blink(4.02)
  break
 }
 case 20:
  // The pupils move first, then the head follows.
  glance=-6*span(.28,.52,1.47,1.76)+6*span(1.8,2.07,3.45,3.94)
  turn=-span(.41,.96,1.4,2.04)+span(2.04,2.5,3.42,4.26)
  tilt=.064*turn;x=6*turn;y=2*air-2*turn*turn
  b=blink(1.47)+blink(3.64);break
 case 21:
  x=1.6*u;tilt=-.058*yawn;y=2*air-11*yawn+3*span(3,3.54,3.72,4.23)
  b=.96*span(.18,1.24,2.95,3.9)+.38*ease(t,3.76,4.63);break
 case 22:
  // A failed attempt to stay awake, followed by a long final blink.
  b=.38+.48*span(.04,.89,1,1.69)+.62*ease(t,1.48,3.69)
  x=3*doze;tilt=.121*doze;y=2*air*(1-doze)+9*doze+5*span(.23,.95,1.18,1.8)+2*u*doze
  break
 case 23:
  b=1;x=3+.7*(1-cos(ph));tilt=.121+.009*u;y=9+2*u;break
 case 1: y=-9-9*k-2*air;tilt=-.043*v;break
 case 2: tilt=.046*v;y=-4-3*w;break
 case 3: tilt=.052+.046*v;y=4+7*v;break
 case 4: y=-7+2*v-13*q;tilt=-.026*v;break
 case 6: y=1+3*w+1.35*sin(8*ph);tilt=.023*v;break
 case 7: x=3.4*sin(14*ph)*swell;y=4*swell-3*q;tilt=-.028*swell;break
 case 8: tilt=.04+.024*v;y=-6-3*v;break
 case 15:{
  // Freeze, sink a beat late, then look up again.
  const sink=span(.48,1.32,3.57,4.56)
  y=1+7*sink+.65*air;tilt=.024*sink+.004*u
  b=span(2.71,2.91,3.02,3.32)
  break
 }
 case 16: x=-3*swell;tilt=-.061-.023*v;y=-3-3*swell+air;break
 case 17: x=2.4*sin(17*ph);y=-3-5*q+1.7*sin(13*ph);tilt=.018*w;break
 case 18:
  glance=6*cos(ph-.14);tilt=.049*cos(ph-.37);x=4*cos(ph-.32)
  y=1.7*air-5*swell;b=blink(1.83)+blink(4.15)
  break
 case 19:{
  const lean=span(.12,.77,1.48,2.37)+span(2.51,3.16,3.74,4.65)
  const nod=span(1.31,1.66,1.72,2.07)+.75*span(1.95,2.21,2.24,2.56)+span(3.67,4.02,4.06,4.44)
  tilt=-.125-.11*lean+.009*v;x=-6-5*lean
  y=-2+1.35*air+9*nod;b=blink(1.5)+blink(3.84)
  break
 }
 case 10: // Avert the gaze and tuck the chin.
  glance=-4.5+3.5*swell;tilt=.058+.028*u;y=4+4*swell+air;break
 case 11: tilt=.032*v;y=-4-6*q+air;break
 case 12: glance=5*u;tilt=-.044*u;x=3*u;y=2+3*air;break
 case 13: tilt=-.055+.026*v;y=2+air+3*sin(10*ph)*swell;break
 case 14: tilt=.022*u;y=1+3*air+3*q;break
 case 9:{
  const nod=span(.26,.53,.58,.94)+.78*span(1.56,1.93,2,2.39)+.92*span(3.64,3.92,4.01,4.45)
  b=blink(1.14)+blink(2.96)
  glance=2.85*span(.86,1.19,1.53,1.91)-2.3*span(2.47,2.8,3.23,3.62)
  turn=.58*span(.53,1.25,1.47,2.22)-.52*span(2.31,3.11,3.49,4.35)
  tilt=.032*turn+.005*v
  x=2.25*turn;y=-.9+1.17*air+3.2*nod+.62*b
  lift=.23*span(.07,.28,.46,.84)+.19*span(1.51,1.76,1.94,2.28)+.18*span(3.29,3.53,3.8,4.13)
  break
 }
 }
 // Keep the original body impulse. Lower the resting chin and soften upward travel only.
 const bodyY=y
 if(m===1)y=-4.0+.72*(bodyY+9)
 if(m===4)y=-3.5+.70*(bodyY+7)
 return {ph,u,v,w,span,yawn,doze,lag,glance,lift,turn,b,tilt,x,y,bodyY,k,q,swell}
}
// Compile a secondary motion track once per clip. Wrap the filter around the loop.
// No extra runtime state or look-behind is required on the device.
const tracks=new Map()
function torso(m,t,sprite){
 // The four idle clips share a breathing phase across their seams.
 if(m>=20&&m<=23){
  const breath=Math.sin(t*2*Math.PI/4.8-.46)
  return [.32*breath,1.24*breath,.003*breath]
 }
 if(!tracks.has(m)){
  const src=Array.from({length:120},(_,i)=>pose(m,i/25))
  const mean=key=>src.reduce((sum,p)=>sum+p[key],0)/120
  const mx=mean('x'),my=mean('bodyY'),mr=mean('tilt')
  const gain=m===25||m===26 ? .08 : m===19 ? .1 : ([.20,.24,.21,.16,.17,.16,.19,.19,.20][m]??.18)
  const smooth=(i,key)=>[1,4,6,4,1].reduce((s,k,j)=>s+k*src[(i+120-j)%120][key],0)/16
  tracks.set(m,src.map((_,i)=>({
   x:gain*(smooth(i,'x')-mx),
   y:gain*(smooth(i,'bodyY')-my),
   r:.8*gain*(smooth(i,'tilt')-mr)
  })))
 }
 const {x,y,r}=tracks.get(m)[Math.round(t*25)%120]
 // Keep the base of the torso anchored just below the round screen.
 const px=sprite.cx-212,py=sprite.cy-443
 return [x+px*(Math.cos(r)-1)-py*Math.sin(r),y+px*Math.sin(r)+py*(Math.cos(r)-1),r]
}
function frame(m,t,bank){
 const {sin,cos,PI}=Math
 const state=pose(m,t)
 const {ph,u,v,w,span,yawn,doze,lag,glance,lift,turn,tilt,x,y,k,q,swell}=state
 let {b}=state
 const cmds=[]
 function add(name,dx=0,dy=0,sx=1,sy=sx,angle=0,alpha=1,fixed=false){
  if(alpha<.012||Math.min(sx,sy)<.08)return
  const s=bank[name];if(!s)throw Error(name)
  let a=s.cx+dx,b=s.cy+dy
  if(!fixed){
   const px=a-212,py=b-307
   a=212+x+cos(tilt)*px-sin(tilt)*py
   b=307+y+sin(tilt)*px+cos(tilt)*py
   angle+=tilt
  }
  const cmd=[s.id,Math.round(a*240/426*64),Math.round(b*240/426*64),Math.round(angle*8192),Math.round(sx*128),Math.round(sy*128),Math.round(clamp(alpha)*255)]
  if(cmd.some(n=>!Number.isFinite(n))||cmd[4]>255||cmd[5]>255)throw Error(name)
  cmds.push(cmd)
 }
 const fx=(n,x,y,s,a=1,rot=0)=>add(n,x-bank[n].cx,y-bank[n].cy,s,s,rot,a,true)
 // Hair stays locked to the face. The bow and collar move as a single unit.
 add('back')
 const [tx,ty,tr]=torso(m,t,bank.body)
 add('body',tx,ty,1,1,tr,1,true)
 const hair=.38*lag+.19*sin(ph-.44)-.32*turn
 add('curl',.8*hair,-3.1*hair,1,1,.058*hair)
 add('cap');add('face');add('hair')
 if([2,7,13].includes(m))add('pink',0,0,1,1,0,.79+.18*w)
 if(m===15)add('gloom',0,4*swell,1,1,0,.88+.1*u)
 if(m===17)add('chill',0,0,1,1,0,.78+.18*v)
 if(m===18)add('pink')
 if(m===10)add('flush',0,0,1,1,0,.86+.14*swell)
 if(m===12)add('chipmunk',0,0,1+.035*swell,1+.12*swell)
 for(let r of [-1,1]){
  const label=r<0?'L':'R'
  function open(){
   const n=Math.round(9*b),g=glance/1.52,dir=Math.round(g)
   if(n>0)add(label+'lid'+n,glance*.22*(1-b),-1.3*lift*(1-b))
   else {
    // Offset by the residual for subpixel motion within a gaze pose.
    let up=lift>.55
    add(label+(up?'up':'side')+dir,(g-dir)*.85,-2.8*(lift-(up?1:0)))
   }
  }
  if(m===15)add(label+'brow',0,9,1.45,1,-r*.22)
  else if(m===16)add(label+'brow',0,r*6-3*swell,1.35,1,-.4)
  else if(m!==2&&m!==17)add(label+'brow',0,-lift*2+r*turn*1.6+b+(m===7?7:m===12?4:0),1,1,m===7?-r*.74:m===12?-r*.38:m===6||m===10||m===14?r*.25:0)
  if((m===18||m===19)&&b>.78){
   add(label+'lid9')
   continue
  }
  switch(m){
   case 24:{
    const dir=Math.round(glance)
    if(b>.1)add(label+'lid'+Math.round(2+7*b))
    else add(label+'read'+dir,glance-dir)
    break
   }
   case 25:case 26:case 20:case 21:case 22:case 23:
   case 0:case 5:case 6:case 9:open();break
   case 15:add(label+'blank',0,b*5,1,1-.8*b);break
   case 16:add(label+'sideEye',2*swell,4*b,1,1-.85*b);break
   case 17:add(label+'panic',0,0,1+.04*w,1+.04*w-.84*b);break
   case 18:add(label+'hungry',glance,-3-2*swell+5*b,1,1-.89*b);break
   case 19:add(label+'focus',4-r,4*b-1,1,1-.9*b);break
   case 10:add(label+'bashful',glance,4*b,1,1-.86*b);break
   case 11:add(label+'dazzle',0,-q,1+.05*q,(1+.05*q-.87*b),.05*w);break
   case 12:add(label+'sulk',glance*.5,3*b,1,1-.8*b);break
   case 13:add(label+'squint',0,swell*2,1,1+.15*w);break
   case 14:add(label+'misty',0,4*b+v,1,1-.88*b);break
   case 1:add(label+'happy',0,1.6*w,1,.95+.17*k);break
   case 2:add(label+'heart',0,0,1+.08*w+.035*sin(8*ph));break
   case 3:add(label+'sleep',0,1.2*v);break
   case 4:add(label+'wide',0,0,1+.068*q,1+.09*q-.9*b);break
   case 7:add(label+'mad',0,0,1,1-.6*b);break
   case 8:
    if(r<0)add('Lwink')
    else {
     let a=span(.58,.91,1.86,2.19)+span(2.9,3.21,4.07,4.46)
     if(a<.09)add('Rhappy')
     else {b=1-a;open()}
    }
  }
  if(m===6){
   let sy=.77+.23*sin(ph*3+r)+.09*w
   add(label+'tear',0,19*(sy-1)-16*b,1,sy)
  }
 }
 switch(m){
  case 25:add('oh',0,0,.56,.53+.12*lift);break
  case 26:add('smile',0,0,1.1,1.12);break
  case 24:case 20:add('small',glance*.23);break
  case 21:add('yawn',0,2*(1-yawn),.31+.69*yawn,.12+.88*yawn);break
  case 22:case 23:add('restLip',0,0,.78+.08*u,1);break
  case 15:add('flatLip',0,2*q,1-.23*q,1,.065*q);break
  case 16:add('sneer',3,0,1,1,-.12*swell);break
  case 17:add('gasp',0,0,1,.84+.25*w);break
  case 18:{
   const phase=(t+.54)%2.4
   const index=Math.round(9*step(phase,.24,1.36))
   add(index>0&&index<9?'lick'+index:'lick',0,-swell)
   break
  }
  case 19:add('small',0,0,1.3,1);break
  case 10:add('timid0',-2,1,.94,1+.1*w);break
  case 11:add('laugh',0,0,.85,.65+.24*k);break
  case 12:add('purse0',2*u,0,1+.15*swell,1+.18*swell);break
  case 13:add('grin0',-3,-1,.85+.12*w,.9,.12);break
  case 14:add('tremble0',0,.9*sin(12*ph),.88+.1*v,1);break
  case 0:case 8:add('smile',0,0,1+.036*w,1+.12*u);break
  case 1:add('laugh',0,0,1+.04*w,.74+.33*k);break
  case 2:add('smile',0,0,.79,.88+.13*w);break
  case 3:add('oh',0,-4,1+.23*v,.57+.39*v);break
  case 4:add('oh',0,0,.85+.14*q,.68+.21*q);break
  case 5:add('small',turn*.8,0,1+.09*lift,1,.06*turn);break
  case 6:add('sad',0,0,1,1+.15*sin(8*ph));break
  case 9:{
   const [jaw,width]=speech(t)
   add('talk'+jaw,0,0,width,1)
   break
  }
  case 7:add('puff',0,0,1,1+.09*swell);break
 }
 for(let j=0;j<3;j++){
  if(m===5){
   const a=(t+.49)%2.4,op=step(a,.035+.454*j,.44+.454*j)*(1-step(a,1.62+.105*j,2.18+.105*j))
   fx('dot',305+25*j,101-8*op-1.8*sin(2*ph-.85*j),.46+.54*op,op)
  }
  if(m===2){
   let a=(t/2.4+[.36,.46,.92][j])%1,h=sin(PI*a)
   fx('love',[75,346,333][j]+7*sin(a*2*PI),[225,174,184][j]-113*a,h*[.87,1,.65][j],h,.09*sin(a*2*PI))
  }
  if(m===3){
   const a=(j/3+t/4.8+.15)%1
   fx('Z',301+44*a+4*sin(a*PI),175-102*a,.52+.83*a,sm(a*4)*sm((1-a)*4))
  }
 }
 if(m===1||m===8){
  fx('star',56+5*u,125+6*v,.86+.23*w,.8+.19*w)
  fx('star',360+5*u,120-6*v,.86-.23*w,.8-.19*w)
 }
 if(m===24){
  for(let i=0;i<3;i++){
   const a=(t+1.6-i*.19)%1.6
   const hop=sin(PI*step(a,0,.53))
   fx('dot',305+i*25,101-9*hop,.8+.22*hop,.32+.68*step(a,0,.15)*(1-step(a,.87,1.18)))
  }
 }
 if(m===25){
  fx('search',333,120-13*lift+2*v,.83+.35*lift,1,.26-.32*lift)
 }
 if(m===26){
  const pop=span(.15,.44,.57,1.03)+span(2.38,2.65,2.8,3.22)
  const scale=.87+.2*pop,cy=118-8*pop
  fx('bulb',328,cy,scale)
  fx('rays',328,cy-8,.84+.16*pop,.42+.58*pop)
  if(pop>.04&&b<.15)for(const side of [-1,1]){
   const size=.25+pop
   add('eyeFlash',(side<0?171:275)-bank.eyeFlash.cx,(side<0?285:295)-bank.eyeFlash.cy,size,size,.22*v,pop)
  }
 }
 if(m>=24&&m<=26){
  const phase=step(t%2.4,1.35,2.16),flip=m===24?sin(PI*phase):0
  const bx=2*sin(ph),by=2*sin(2*ph-.46)+2*flip
  // A page flicks from the reader's right to left behind the binding.
  if(flip>.01)add('pageEdge',bx+58*(2*phase-1),by+13+13*(1-flip),1,1,.1*(2*phase-1),1,true)
  add('book',bx,by,1,1,0,1,true)
 }
 if(m===20){
  const left=span(.52,.89,1.32,1.78),right=span(2.16,2.45,3.29,3.76)
  fx('search',80,146-22*left,.65+.28*left,left,-.16)
  fx('search',337,145-22*right,.65+.28*right,right,.19)
 }
 if(m===21){
  const cover=span(.32,1.29,2.78,3.88)
  add('yawnHand',33*(1-cover),103*(1-cover),1,1,.41*(1-cover),sm(cover*3))
  add('dew',140-bank.dew.cx,293+9*yawn-bank.dew.cy,.77*yawn,.85*yawn,0,yawn)
 }
 if(m===22||m===23){
  const asleep=m===23?1:ease(t,3.21,4.7)
  fx('dream',112+4*u,98+5*v,.91,asleep,.12*u)
  for(let i=0;i<3;i++){
   const z=(t/4.8+i/3+.13)%1
   fx('Z',303+39*z+5*sin(z*PI),178-98*z,.47+.9*z,asleep*sm(5*z)*sm(5*(1-z)),.15*sin(z*2*PI))
  }
 }
 if(m===15){
  const h=109+3*v
  fx('ellipsis',302,h,1)
  for(let i=0;i<3;i++){
   const beat=span(.2+i*.35,.45+i*.35,.53+i*.35,.81+i*.35)
   fx('thought',278+i*24,h-5-5*beat,.89+.21*beat)
  }
 }
 if(m===17)fx('sweat',338+3*v,205+12*w,.85+.12*v)
 if(m===18){
  const stretch=.5+.5*sin(2*ph-.8)
  add('drool',0,6*(stretch-.5),1,.75+.5*stretch)
  const foodX=213+98*cos(ph),foodY=91+10*cos(2*ph)
  fx('rice',foodX,foodY,1)
  for(const side of [-1,1]){
   const heat=sin(5*ph+side)
   fx('steam',foodX+side*10+heat,foodY-31-2*heat,.82+.1*heat,.78+.2*heat)
  }
  for(let i=1;i<=2;i++){
   fx('puffCloud',foodX-i*12*cos(ph),foodY+33+i*14,.96-i*.22)
  }
 }
 if(m===19){
  // Fingers stay at the ear while the forearm rises independently.
  const cup=span(.05,.64,1.41,2.38)+span(2.55,3.07,3.72,4.54)
  add('cupEar',-6-2*cup,6-8*cup,1,1,.08-.14*cup)
  for(let i=0;i<3;i++){
   const pulse=.5+.5*cos(4*ph+i*1.28)
   fx('listenWave',351+i*20,196-i*6,.66+i*.27+.12*pulse,.5+.5*pulse,-.25)
  }
 }
 if(m===13)add('sleeve',2*u,8-12*swell+1.5*w,1,1,.08*v)
 if(m===14){
  const bead=span(.48,1.25,1.51,1.82)+span(2.38,3.05,3.55,3.84)
  add('dew',270-bank.dew.cx,314+6*bead-bank.dew.cy,.78*bead,.9*bead,0,bead*(1-b))
 }
 if(m===4)fx('bang',348+2*w,109-10*q,.9+.21*q,1,.09*v)
 if(m===7)fx('anger',325+2*v,119-8*swell,.8+.21*swell+.12*q,1,.14+.06*w)
 return cmds
}
module.exports={names,frame}
