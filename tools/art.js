const {createCanvas,Path2D,GlobalFonts} = require('@napi-rs/canvas'), fs=require('fs')
const S=426,pi=Math.PI,sin=Math.sin,cos=Math.cos,abs=Math.abs,pow=Math.pow
let c
function path(d,f,stroke,w=1){
 let p=typeof d==='string'?new Path2D(d):d
 if(f){c.fillStyle=f;c.fill(p)} if(stroke){c.lineCap=c.lineJoin='round';c.strokeStyle=stroke;c.lineWidth=w;c.stroke(p)}
}
function oval(x,y,a,b,f,r=0){c.fillStyle=f;c.beginPath();c.ellipse(x,y,a,b,r,0,pi*2);c.fill()}
function dot(x,y,a,f){oval(x,y,a,a,f)}
function grp(x,y,r,sx,sy,body){c.save();c.translate(x,y);c.rotate(r);c.scale(sx,sy);body();c.restore()}
function grad(x,y,xx,yy,...stops){let g=c.createLinearGradient(x,y,xx,yy);stops.forEach((s,i)=>g.addColorStop(i/(stops.length-1),s));return g}
const gy=(a,b,...s)=>grad(0,a,0,b,...s)
function clip(d,body){c.save();c.clip(new Path2D(d));body();c.restore()}
const norm=v=>Math.min(1,Math.max(0,v)),sm=v=>norm(v)**2*(3-2*norm(v)),step=(t,a,b)=>sm((t-a)/(b-a)),bump=(t,a,b,d,e)=>step(t,a,b)*(1-step(t,d,e)),pulse=(t,a,b,d)=>bump(t,a,b,b,d)
const line='#192955',navy='#1f3565',dark='#212e54',paper='#faf9ff',pale='#d6daec',hair='#5369a3',shadow='#405287',sky='#a0bfe7'
function draw(d,f,s=line,w=10){path(d,f,s,w)}
function stroke(d,s=line,w=10){path(d,null,s,w)}
function at(x,y,r,fn){grp(x,y,r,1,1,()=>{c.translate(-x,-y);fn()})}
function back(w){
 draw('M660 845 Q639 1043 490 1199 Q436 1310 489 1343 Q490 1265 529 1241 Q491 1355 549 1452 L1450 1480 L1370 1075 Q1323 953 1176 630Z'.replace('490 1199 Q436 1310 489 1343 Q490 1265 529 1241 Q491 1355 549 1452','557 1212 Q534 1173 558 1110 Q488 1235 589 1278 Q548 1286 560 1452'),hair)
 draw('M709 851 C561 1008 463 1161 540 1243 Q509 1171 557 1106 Q549 1175 570 1202 L685 1137',gy(1006,1223,'#44558b','#637bb6','#87a5d5'))
 path('M613 1016 Q566 1114 558 1145 L577 1097 L608 1123 L637 1090Z','#6982bc')
 draw('M674 909 Q622 1153 554 1225 Q467 1312 598 1400 Q548 1344 580 1259 Q604 1355 665 1374 Q682 1298 790 1027Z',gy(1015,1295,'#49598d','#586da6','#7997cf'))
 path('M644 1109 Q674 1162 704 1180 Q660 1266 663 1333 Q638 1291 641 1160 Q622 1206 636 1281 Q602 1239 555 1290 Q555 1251 590 1216Z','#738cc4')
 stroke('M736 1014 Q729 1155 679 1225 Q647 1288 644 1367',navy,9)
 draw('M1097 803 Q1311 981 1419 1221 L1433 1474 L888 1430 Q1074 1184 1097 803Z','#5167a1')
 path('M1176 1059 Q1150 1165 1150 1303 L1121 1230 L1108 1254 Q1087 1201 1091 1163 L980 1364 L1203 1374 Q1180 1261 1235 1168 L1243 1215 L1274 1181 L1301 1216 L1409 1222 L1389 1012Z','#728bc1')
 stroke('M1190 976 C1192 1117 1118 1212 1156 1392 M1118 1042 Q1066 1144 1018 1209 Q928 1328 976 1421',navy,9)
 // side locks
 at(641,856,w*.035,()=>{
 draw('M644 807 Q501 923 441 948 Q414 962 443 981 Q481 1006 540 998 Q532 1030 610 1000 L701 919Z','#d1daee')
 path('M647 817 Q476 944 437 958 Q462 976 514 971 Q510 990 604 947 L621 952Z','#4c5a8e')
 })
 at(1188,748,-w*.04,()=>{
 draw('M1130 616 Q1348 610 1320 944 Q1357 1028 1396 1117 Q1300 1145 1219 1083 Q1211 1124 1103 1030Z','#d4dbef')
 path('M1132 633 Q1335 605 1316 936 L1391 1101 Q1294 1098 1225 1031 Q1212 1074 1121 978Z','#495886')
 stroke('M1212 810 Q1269 879 1320 944',navy,9)
 })
}
function collar(){
 draw('M850 1066 L950 1081 L912 1192 L817 1169Z','#e4cfc7')
 draw('M745 1390 Q645 1314 730 1259 Q683 1227 730 1183 Q710 1140 753 1133 Q743 1080 827 1101 L867 1167 Q901 1099 1006 1120 L1077 1148 L952 1352Z',paper)
 path('M720 1219 L777 1198 L759 1178 L723 1178 L746 1194Z M751 1139 L786 1158 L831 1150 L849 1123 L764 1100Z M879 1156 Q918 1117 975 1135 L955 1159Z M970 1204 L1026 1186 L979 1216Z',pale)
 draw('M706 1325 Q774 1191 823 1188 L868 1164 Q933 1155 987 1174 L967 1398Z','#fffefa')
 stroke('M846 1112 L819 1171 M935 1117 L922 1169 M972 1189 L1048 1153',line,21)
 draw('M840 1175 L774 1253 Q778 1264 821 1274 L866 1196 L854 1290 Q903 1282 918 1267 L896 1170Z','#31385f',line,9)
 draw('M863 1168 C737 1085 763 1161 776 1227 Q800 1235 855 1205 L874 1204 Q939 1273 955 1225 C988 1131 966 1135 877 1165Z',grad(756,1141,969,1256,'#3f456e','#323861','#404871'))
 path('M811 1168 L867 1180 L918 1178 L876 1195 L837 1190Z','#242d55')
 draw('M835 1184 L875 1147 L895 1189 L856 1219Z',paper,line,6)
 path('M844 1185 L873 1158 L887 1187 L858 1208Z',gy(1158,1207,'#a1ddf9','#5098c6','#5c7daf'))
 path('M845 1184 L873 1158 L867 1179 L858 1206Z','#9bd7ef')
}
function curl(w){
 at(965,485,.06*w,()=>{
 draw('M971 494 C982 321 747 368 721 469 C778 394 952 397 971 494Z',gy(380,482,'#48578c','#6179b4'),line,10)
 })
}
function lace(w){
 draw('M636 723 Q576 657 648 613 Q642 567 720 540 Q754 487 800 502 Q814 493 833 494 Q867 446 938 486 Q960 475 983 488 Q1041 479 1071 523 Q1144 521 1156 584 Q1205 595 1213 654 Q1253 693 1230 744 Q1266 783 1224 842 L1144 823 L772 619Z',paper,'#262b41',9)
 path('M646 615 L673 647 L649 638Z M719 541 Q732 569 758 587 L733 561Z M795 502 L814 560 L828 553 L801 502Z M831 495 L848 546 L860 546 L837 495Z M937 486 Q907 531 917 536 L931 509 L926 564 L942 559 L946 485Z M986 490 L962 544 L981 519 L992 490Z M1071 522 L1034 571 L1047 569 L1080 527Z M1149 582 Q1101 592 1086 617 L1112 601 L1146 648Z M1209 650 Q1150 659 1148 705 L1167 723 Q1166 685 1209 650Z M1232 741 Q1205 721 1172 758 L1198 759Z','#d3d2df')
 draw('M837 590 C982 488 1147 614 1205 847 L1146 863 L947 631Z','#e1e3f1',line,7)
}
function fringe(w){
 const g=gy(541,1121,'#5167a7','#637bb4','#7692c9')
 // underlying crown
 draw('M532 864 C488 755 662 665 710 604 Q829 514 899 552 C1049 511 1207 765 1184 924 Q1162 1110 1013 1163 Q1045 1130 1056 1095 Q1015 1117 1000 1095 C1094 1089 1080 981 1095 916 Q1011 864 980 755 Q953 816 964 878 Q873 861 840 865 L822 838 L821 868 L771 864 Q754 827 763 759 Q688 856 687 899 L680 950 Q617 1010 683 1061 L684 1104 C553 1050 536 922 589 804 Q544 823 532 864Z',g,line,11)
 // highlights and locks
 path('M818 733 Q814 682 839 662 C876 665 878 693 915 659 Q930 658 915 715 Q907 727 899 710 Q885 721 866 719 Q818 753 818 733Z M930 715 Q922 700 938 688 Q951 702 940 717Z M740 705 Q735 690 772 663 Q784 697 740 705Z M599 811 Q613 747 634 813 Q641 827 665 813 L638 845 L628 842 L607 860 Q590 852 599 811Z','#91b2e2')
 stroke('M590 803 L601 774 M759 769 Q784 682 832 625 M980 756 L993 701',navy,10)
 path('M621 906 Q625 962 654 981 L659 1036 Q618 1007 621 906Z M815 774 Q821 842 848 865 L822 865Z M915 872 Q897 838 921 787 Q915 831 922 872Z M1076 784 Q1104 836 1095 918 L1081 905Z','#394e85')
 path('M1100 957 Q1102 1009 1069 1062 Q1104 1039 1100 957Z','#819dd4')
 // ribbon
 at(1227,855,-.04*w,()=>{
 draw('M1221 840 C1167 776 1173 834 1191 891 Q1207 896 1226 866 Q1257 912 1263 871 Q1281 797 1221 840Z','#78afd1',line,9)
 path('M1201 844 L1232 858 L1252 858 Q1247 870 1224 864 Q1204 860 1201 844Z','#4d83ad')
 stroke('M1222 840 L1229 865',navy,8)
 })
}
function face(){
 const d='M674 950 Q701 614 898 619 Q1162 657 1115 928 Q1094 1085 1048 1114 C965 1149 738 1100 682 1060 Q606 1005 674 950Z'
 draw(d,gy(775,1121,'#fff2e8','#fff0e7','#ffede5'),line,11)
 clip(d,()=>{
  for(let x of [716,1032]){
   let y=x<800?1019:1041
   let g=c.createRadialGradient(x,y,5,x,y,81); g.addColorStop(0,'#ffd6d6');g.addColorStop(1,'#ffdbda00');oval(x,y,80,62,g)
  }
  stroke('M686 992 l-11 20 M715 1008 l-9 18 M1030 1038 l-10 18 M1054 1034 l-9 17','#e5babd',10)
 })
}
const tau=2*pi,period=4.8,ink='#172653'
function eye(side,b,dx,dy,t){
 const w=side<0?25.5:29.8,x=side<0?160:264,y=side<0?280:290
 const sl=(side<0?-.068:.172)*(1-b)
 grp(x,y,0,1,1,()=>{
  const a=w+2.5,yy=-19+28*b+dy*.24*(1-b),k=-10+20*b,low=34-25*b
  const lid='M'+(-a)+' '+(yy-sl*a)+' Q0 '+(yy+k)+' '+a+' '+(yy+sl*a)
  if(b<.996)clip(lid+' L'+(a+7)+' '+(yy+sl*(a+7))+' L'+(a+7)+' '+low+' Q0 '+(low+10*b)+' '+(-a-7)+' '+low+' L'+(-a-7)+' '+(yy-sl*(a+7))+'Z',()=>{
   grp(dx,dy*(1-.3*b)+b*3,0,1,1-.13*b,()=>{
    oval(0,0,w+2,32,'#344268',.14)
    oval(.4,-.2,w-3.25,27.6,gy(-30,32,'#3c4776','#576fa2','#869ed7'),.14)
    oval(-4-.2*dx,-11-.15*dy,11.4,10.3,'#fbffff')
    oval(-.1*dx,20.5,11.6,6.3,'#d3f3ff',.13)
   })
  })
  stroke(lid,ink,8.6)
 })
}
function alpha(v,fn){if(v<=.001)return;c.save();c.globalAlpha*=norm(v);fn();c.restore()}
function shine(x,y,r,f,a=1){
 alpha(a,()=>grp(x,y,0,r/20,r/20,()=>path('M0 -20 Q4 -4 20 0 Q4 4 0 20 Q-4 4 -20 0 Q-4 -4 0 -20Z',f)))
}
function heart(x,y,r,rot,f,s=null){
 grp(x,y,rot,r/28,r/28,()=> {
 const p='M0 22 C-5 21 -29 5 -27 -9 C-26 -23 -8 -26 0 -13 C10 -29 30 -21 27 -6 Q25 8 0 22Z'
 path(p,f,s,3.3)
 })
}
function cheek(x,y,a,b,side){
 if(a<.01)return
 clip("M120 295 L299 292 Q294 330 271 345 Q211 364 130 328 Q115 313 120 295Z",()=>alpha(a,()=>grp(x,y,.12,1,1,()=>{
 let g=c.createRadialGradient(0,0,1,0,0,33);g.addColorStop(0,'#ff9ba4');g.addColorStop(1,'#ffc6bc00')
 oval(0,0,31,22,g)
 stroke('M-9 -6 l-3 10 M4 -5 l-3 11','#d97f85',3.2)
 })))
}
function mouth(x,y,sx,sy,o){
 grp(x,y,.075,sx,sy,()=>{
 let p=o?'M-10 0 C-10 -25 7 -26 10 -4 C14 14 6 19 0 19 Q-12 19 -10 0Z':'M-29 -17 Q-27 -21 -11 -20 Q10 -21 28 -18 C34 13 14 24 2 24 Q-27 24 -29 -17Z'
 path(p,gy(-20,22,'#d77a7f','#ed8f92'),lips,3.5)
 })
}
const lips='#83484c',outline=ink
const parts=[]
// Only the binding faces the viewer. A thin page edge moves behind the covers.
function readingKit(){
 asset('readDot',4,()=>grp(213,213,0,1,1,()=>{
  dot(0,0,10,line);dot(0,0,7,'#9ce7ff');dot(-1,-2,5,'#f8ffff')
 }))
 asset('question',4,()=>grp(213,213,0,1,1,()=>{
  const hook='M-17 -13 C-17 -37 23 -36 18 -13 C16 -3 0 -5 0 9'
  stroke(hook,line,20);stroke(hook,'#f4ffff',12)
  stroke('M-17 -13 Q-17 -20 -11 -23','#85e9ff',5)
  dot(0,29,10,line);dot(0,29,6,'#d4faff')
 }))
 asset('bulb',4,()=>grp(213,213,0,1,1,()=>{
  const glow=c.createRadialGradient(0,-5,16,0,-5,53)
  glow.addColorStop(0,'#fff69ce0');glow.addColorStop(1,'#fff69c00')
  dot(0,-5,53,glow)
  draw('M-11 16 C-11 6 -24 5 -24 -12 C-24 -43 24 -43 24 -12 C24 5 11 6 11 16Z',gy(-32,16,'#fffef2','#fff17b','#ffae3e'),line,4.6)
  stroke('M-14 -13 Q-14 -22 -6 -24','white',5)
  stroke('M-4 14 L-8 -4 L0 1 L8 -4 L4 14','#df821e',3)
  draw('M-11 15 H11 V24 Q10 30 0 30 Q-10 30 -11 24Z','#b6daf9',line,4)
  stroke('M-9 23 L9 20',line,3)
 }))
 asset('rays',4,()=>grp(213,213,0,1,1,()=>{
  for(let i=-2;i<=2;i++)grp(0,0,i*.82,1,1,()=>{
   stroke('M0 -34 V-46','#80512a',8);stroke('M0 -34 V-46','#ffdf60',4.3)
  })
 }))
 asset('eyeFlash',4,()=>grp(213,213,0,1,1,()=>{
  shine(0,0,13,'#ffe079',1);shine(0,0,9,'#fffef2',1)
 }))
 asset('pageEdge',4,()=>{
  draw('M166 368 Q179 319 227 312 Q232 311 233 316 L248 368Z','#fff6db','#614855',2.6)
  stroke('M196 330 Q214 319 227 318','#e7c697',2)
 })
 asset('book',4,()=>{
  const gold='#ffda83'
  for(const side of [-1,1])grp(213,349,0,side,1,()=>{
   // Narrow cream page block seen from above, tucked behind the hardback.
   draw('M0 1 Q24 -19 92 -24 L99 -10 L8 17Z','#fff3d5',line,3.4)
   stroke('M9 -1 Q35 -13 90 -18','#d09e6f',2.2)
   draw('M7 0 L104 -17 Q108 -18 108 -12 L101 76 L8 92Z',
     gy(-15,84,side>0?'#348996':'#327c8c','#175570','#143c61'),line,5)
   stroke('M17 3 L100 -11 L95 68 L16 84Z','#f2c77b',2.6)
   path('M97 -10 L84 -8 L96 3Z M19 5 L30 3 L19 16Z',gold)
   stroke('M13 3 L12 79','#0d3c58',3.5)
  })
  // Raised leather spine with gilded bands.
  draw('M202 349 Q213 343 224 349 L223 431 L203 431Z',
    grad(202,0,224,0,'#173c5c','#408996','#123e59'),line,3.5)
  for(const y of [358,366,406,414])stroke('M205 '+y+' q8 -3 16 0',gold,3)
  path('M213 377 L218 385 L213 393 L208 385Z',gold)
  // Crescent and a single star stamped into the front cover.
  grp(266,377,-.17,1,1,()=>{
   draw('M0 -26 Q7 -20 19 -19 Q19 -7 25 0 Q19 8 19 19 Q7 19 0 26 Q-8 19 -19 19 Q-19 8 -25 0 Q-19 -8 -19 -19 Q-7 -19 0 -26Z','#164361',gold,2.6)
   path('M-3 -15 C-24 -5 -11 24 10 12 L15 6 C-2 12 -12 -4 -3 -15Z',gold)
   shine(7,-6,9,'#fff4b1',1)
  })
  path('M156 371 L160 380 L169 384 L160 388 L156 397 L152 388 L143 384 L152 380Z',gold)
  dot(140,373,2.8,gold);dot(172,395,2.8,gold)
  draw('M175 332 L188 335 L188 367 L180 359 L172 364Z','#ed6563',line,2.7)
  stroke('M178 337 L177 353','#ffad83',2)
 })
}

function asset(name,layer,body){
 // Allow the rear hair to extend outside the screen during head rotation and bounces.
 const width=name==='back'?256:240,height=name==='back'?260:name==='body'?246:240
 const ca=createCanvas(width*4,height*4);c=ca.getContext('2d')
 c.scale(960/426,960/426);body()
 parts.push({name,layer,width,height,img:ca.toBuffer('image/png')})
}
const art=body=>grp(210,282,0,.413,.413,()=>{c.translate(-878,-930);body()})
// Special expressions share the face grid and the original lash colour.
function specialEyes(add,x,y,side){
 const atEye=(name,paint)=>add(name,()=>grp(x,y,.065,side<0?.94:1,1,paint))
 atEye('blank',()=>{
  path('M-29 -5 H29 L23 12 Q4 17 -24 10Z','#fcfbff')
  path('M-10 -4 H10 V4 Q10 13 0 13 Q-10 13 -10 4Z',ink)
  stroke('M-31 -6 H31',ink,8)
  stroke('M-23 13 Q-6 18 22 15','#65567b',3.2)
  stroke('M-18 21 L8 23','#b08395',2.5)
 })
 atEye('sideEye',()=>grp(0,1,side<0?.22:-.12,1,1,()=>{
  path('M-27 -7 Q-3 -1 26 -9 Q20 22 -6 16 Q-22 14 -27 -7Z','#fff',ink,3)
  clip('M-26 -7 Q-3 -1 26 -9 V20 H-26Z',()=>{
   oval(11,-1,13,16,ink);dot(14,3,3,'#eefaff')
  })
  stroke('M-28 -8 Q-1 -1 27 -10 L32 -14',ink,7)
 }))
 atEye('panic',()=>{
  oval(0,1,30,33,ink);oval(0,2,26,28,'#f9fcff')
  dot(-side*4,2,8,ink);dot(-side*4-2,0,2,'white')
  stroke('M-23 -29 Q-2 -46 20 -32',ink,3)
 })
 atEye('hungry',()=>{
  // Round highlights only. The raised pupils track the rice bowl.
  oval(0,0,27,30,ink)
  oval(0,1,23,26,gy(-26,28,'#29356a','#5473b0','#9bbef3'))
  oval(-side*3,-6,16,18,'#202e57')
  dot(-8,-13,8,'#fff');dot(10,-7,4.5,'#fff')
  oval(1,17,10,4.7,'#c6ebff',.1)
  stroke('M-29 -13 Q-4 -38 27 -15',ink,6)
 })
 atEye('focus',()=>{
  oval(0,1,26,31,ink);oval(0,2,22,27,gy(-24,27,'#213963','#6189cd','#97ebec'))
  oval(6-side*2,-4,14,19,ink);dot(-3,-12,8,'white');dot(15,6,4,'#fff')
  stroke('M-28 -16 Q-7 -36 27 -18',ink,7)
 })
 atEye('bashful',()=>{
  // Low, averted gaze, partially covered by the upper lid.
  clip('M-31 -6 Q-2 -11 29 -12 V33 H-31Z',()=>{
   oval(-7,4,22,23,ink)
   oval(-7,5,18,19,gy(-8,24,'#364069','#8198d4'))
   dot(-14,2,6.5,'white');oval(-5,18,9,3.5,'#c2eaff')
  })
  stroke('M-29 -6 Q-2 -11 28 -12',ink,8)
 })
 atEye('dazzle',()=>{
  oval(0,2,30,33,ink)
  oval(0,3,26,28,gy(-24,29,'#302c68','#7154bd','#67cfff'))
  stroke('M-30 -15 Q-4 -39 30 -16',ink,7)
  const star=new Path2D()
  for(let j=0;j<10;j++){
   const a=j*pi/5-pi/2,r=j%2?10:21
   star.lineTo(r*cos(a),2+r*sin(a))
  }
  star.closePath()
  path(star,gy(-18,20,'#fffddd','#ffcd38','#ff9439'),'#fff9da',2.4)
  dot(-17,-13,4,'white');shine(17,16,6,'white')
 })
 atEye('sulk',()=>{
  grp(0,0,-side*.19,1,1,()=>{
   clip('M-32 0 H32 V32 H-32Z',()=>{
    oval(5,1,19,21,ink);oval(5,2,15,16,gy(1,18,'#37416b','#718acf'))
    dot(11,6,4,'#fff')
   })
   stroke('M-28 -2 Q1 1 28 -2',ink,9)
  })
 })
 atEye('squint',()=>grp(0,2,-side*.08,side,1,()=>{
  stroke('M-24 3 Q0 -15 24 -5 L31 -11',ink,8)
  stroke('M11 -5 L27 3',ink,4)
  stroke('M-12 10 Q1 5 13 9','#d88789',3)
 }))
 atEye('misty',()=>{
  // Raised inner corners and a translucent waterline, no streaming tears.
  const lid=side<0?'M-30 -12 Q-9 -31 26 -24':'M-26 -24 Q9 -31 30 -12'
  clip(lid+' L32 35 H-32Z',()=>{
   oval(0,0,28,31,ink)
   oval(0,0,24,27,gy(-28,28,'#273355','#445e94','#8ed5ff'))
   oval(-1,-4,15,19,'#293961')
   oval(-8,-12,9,8,'white');dot(11,-5,5,'#fff')
   oval(3,16,11,4,'#bcf2ff')
   dot(-16,9,2.6,'#fff');dot(17,10,2,'#fff')
  })
  stroke(lid,ink,7)
  path('M-23 18 Q-6 25 23 18 Q3 40 -23 18Z',gy(18,31,'#e9ffff','#77c5ee'),'#6597c7',2)
  oval(-8,23,6,2,'white')
 })
}
function expressionProps(){
 asset('search',4,()=>grp(213,213,-.08,1,1,()=>{
  for(const [color,width] of [[navy,17],['#fff5a8',10]]){
   stroke('M-15 -11 C-16 -32 17 -32 16 -12 Q16 -3 5 2 Q0 4 0 10',color,width)
   dot(0,26,width*.53,color)
  }
 }))
 asset('yawn',3,()=>grp(210,324,.075,1,1,()=>{
  const d='M-17 -4 C-16 -28 15 -28 17 -4 Q20 21 0 21 Q-20 21 -17 -4Z'
  path(d,gy(-15,19,'#772d4c','#d9647b'))
  clip(d,()=>oval(0,20,17,11,'#ffacaf'))
  stroke(d,lips,3.8)
 }))
 asset('yawnHand',4,()=>grp(240,353,.2,1,1,()=>{
  draw('M-13 17 L19 8 Q47 37 62 82 L9 89Z',gy(12,78,hair,shadow),line,4)
  draw('M-12 20 Q-29 10 -31 -3 Q-33 -11 -24 -8 L-19 -5 L-32 -24 Q-34 -32 -25 -31 L-21 -28 Q-23 -39 -13 -35 L-8 -30 Q-4 -40 4 -31 L11 -22 Q15 -28 21 -17 Q29 -6 20 17Z',gy(-24,18,'#fff4e8','#ffc0b6'),line,4)
  stroke('M-21 -28 L-10 -13 M-8 -30 L2 -16 M11 -22 L15 -14 M-19 -5 Q-11 -2 -10 6','#d48789',3)
  draw('M-17 16 Q2 22 22 8 L32 30 Q12 44 -9 40Z',paper,line,4)
  stroke('M-6 31 Q10 32 22 24',pale,4)
  dot(15,28,4,sky)
 }))
 asset('dream',4,()=>grp(213,213,-.21,1,1,()=>{
  draw('M6 -34 C-38 -37 -49 24 -6 34 Q20 39 33 14 C-1 24 -15 -13 6 -34Z',gy(-32,33,'#fffdda','#ffd86a'),navy,4)
  shine(20,-13,13,'#fffde8')
 }))
 asset('restLip',3,()=>stroke('M200 327 Q210 333 220 327',lips,3.7))

 asset('flatLip',3,()=>stroke('M190 326 H230',lips,4.5))
 asset('sneer',3,()=>stroke('M195 330 Q215 315 226 326 L231 320',lips,4))
 asset('gasp',3,()=>draw('M194 334 L198 316 L205 320 L211 314 L218 321 L224 318 L229 337 Q212 327 194 334Z','#bb6271',lips,3))
 // The tongue retracts into the same smile at either end of a lick.
 for(let i=0;i<=8;i++)asset(i?'lick'+i:'lick',3,()=>grp(211,325,.055,1,1,()=>{
  draw('M-22 -7 Q-1 3 22 -7 Q18 14 0 13 Q-17 12 -22 -7Z','#953e56',lips,3.3)
  const extension=sin(pi*i/9)
  grp(0,6,-.94+1.75*i/9,1,.18+.82*extension,()=>{
   draw('M-10 1 C-11 -11 -9 -23 1 -23 Q14 -22 10 -5 Q10 6 0 6 Q-7 6 -10 1Z','#ff8197',lips,2.8)
   stroke('M-4 -15 Q-3 -18 1 -18','#ffd3d1',3)
  })
 }))
 asset('gloom',4,()=>{
  path('M119 249 Q202 233 301 255 V304 H119Z',gy(244,301,'#675cbbad','#949acc00'))
  for(const [x,y,h] of [[119,184,43],[132,180,65],[145,187,50],[158,192,33]]){
   stroke('M'+x+' '+y+' v'+h,gy(y,y+h,'#1d204e','#49456e'),6)
  }
 })
 asset('chill',4,()=>path('M125 242 Q198 227 300 251 L293 309 L128 296Z',gy(241,304,'#5866bfad','#7c99de00')))
 asset('sweat',4,()=>grp(213,213,0,1,1,()=>{
  draw('M0 -21 Q23 15 0 16 Q-22 13 0 -21Z','#75ceff','#335796',3)
  oval(-4,6,3,5,'white')
 }))
 asset('drool',4,()=>{
  draw('M191 324 Q198 325 198 333 Q198 338 200 341 Q201 352 190 349 Q185 347 188 341 Q193 336 191 324Z','#a3e2ff','#4c81b5',2.2)
  dot(192,345,2.6,'white')
 })
 // A blue porcelain rim separates the mound of rice from the bowl at small sizes.
 asset('rice',4,()=>grp(213,213,0,1,1,()=>{
  draw('M-44 7 C-58 -7 -49 -30 -31 -32 C-23 -50 5 -51 15 -38 C33 -44 49 -26 45 -12 C62 8 42 31 25 29 C11 42 -14 39 -22 30 Q-50 31 -44 7Z','#ffebcf',navy,4)
  oval(0,24,25,4,'#e7c4af')
  draw('M-12 15 H12 V24 Q0 28 -12 24Z','#6695d9',navy,3)
  draw('M-31 0 Q-32 -10 -24 -12 Q-24 -19 -15 -18 Q-10 -26 -3 -21 Q5 -27 11 -20 Q21 -22 22 -14 Q31 -13 31 0Z','#fffef8','#a8846c',2.7)
  stroke('M-20 -7 l4 -3 M-7 -15 l4 2 M4 -7 l4 -3 M15 -14 l3 3','#dcc9a9',2.8)
  draw('M-32 -3 Q0 1 32 -3 Q27 21 0 22 Q-27 21 -32 -3Z',gy(0,23,'#86d6ff','#3975cf'),navy,3.6)
  stroke('M-27 3 Q0 7 27 3','#f7ffff',3)
  for(const x of [-14,0,14])oval(x,x?11:13,2.5,4,'#f0fbff',x*.04)
 }))
 asset('steam',4,()=>grp(213,213,0,1,1,()=>{
  stroke('M0 6 C-7 1 6 -1 0 -7','#c27549',3.6)
 }))
 asset('thought',4,()=>dot(213,213,8,navy))
 asset('puffCloud',4,()=>{dot(213,213,9,navy);dot(213,213,6,paper)})
 asset('ellipsis',4,()=>grp(213,213,0,1,1,()=>{
  draw('M-54 0 Q-54 -30 -19 -30 H20 Q54 -30 54 -1 Q54 27 20 27 H-8 L-31 40 L-26 26 Q-54 23 -54 0Z',paper,navy,4)
 }))
 // The palm faces the sound, with the thumb beside the cheek.
 asset('cupEar',4,()=>grp(341,287,0,1,1,()=>{
  draw('M-18 41 L23 38 Q44 74 56 150 L-11 151 Q-4 99 -18 41Z',gy(40,129,hair,shadow),line,5)
  stroke('M24 81 Q35 111 35 136',sky,6)
  // The curled fingertips curve toward the hair.
  const hand='M-13 46 Q-19 24 -27 16 C-35 5 -29 -3 -21 1 L-11 9 Q0 5 -1 -11 L-18 -24 C-30 -34 -21 -43 -10 -38 L2 -33 L-4 -39 Q-10 -51 2 -49 L19 -38 Q32 -37 37 -18 Q45 4 26 28 L23 46Z'
  draw(hand,gy(-46,45,'#fff9ed','#ffe5d9','#ffb4a8'),line,5)
  stroke('M2 -33 Q15 -26 16 -16 M19 -38 Q29 -26 29 -16 M-9 10 Q-2 12 0 24','#cd797c',3.2)
  path('M-3 5 Q15 -3 17 -14 Q23 8 7 24Z','#ffaf9d')
  stroke('M6 22 Q22 4 19 -6','#d7837d',3)
  draw('M-21 37 Q2 46 27 33 L34 64 Q14 79 -18 69Z',paper,line,4)
  stroke('M-12 59 Q6 64 26 54',pale,5)
  dot(17,54,5,navy);dot(16,53,3,sky)
 }))
 asset('listenWave',4,()=>grp(213,213,0,1,1,()=>{
  stroke('M-5 -20 Q8 0 -5 20',navy,13)
  stroke('M-5 -20 Q8 0 -5 20','#83ffec',7)
 }))
 asset('flush',4,()=>{
  // A soft bridge of colour across the nose and deeper red on each cheek.
  clip('M121 287 Q207 277 301 301 Q292 341 263 348 L150 344 Q120 321 121 287Z',()=>{
   for(const [x,y,w,h] of [[210,306,93,20],[153,310,48,32],[268,318,48,32]]){
    grp(x,y,.075,w,h,()=>{
     const g=c.createRadialGradient(0,0,0,0,0,1)
     g.addColorStop(0,w>50?'#ff636b99':'#ff4356')
     g.addColorStop(.52,'#ff5265ac');g.addColorStop(1,'#ff869000')
     dot(0,0,1,g)
    })
   }
   for(let i=0;i<5;i++){
    for(const x of [142,253])grp(x+i*8,x===142?311:318,0,1,1,()=>stroke('M0 -7 l-6 13','#d84252',3))
   }
  })
 })
 asset('chipmunk',4,()=>{
  for(const side of [-1,1])grp(side<0?138:282,side<0?314:322,.08,side,1,()=>{
   path('M-7 -18 Q29 -16 14 10 Q9 18 -9 15',gy(-19,16,'#ffe4da','#ffb4ae'))
   stroke('M9 -13 Q27 0 9 14','#bf6a71',3.6)
   oval(4,-4,6,3,'#fff4ed')
  })
 })
 asset('sleeve',4,()=>grp(235,347,.18,1,1,()=>{
  const skin=gy(-30,15,'#fff1e5','#ffc9bd')
  draw('M-11 14 Q-35 0 -28 -9 Q-33 -22 -20 -22 Q-15 -34 -4 -28 Q5 -33 11 -24 Q23 -23 23 -9 Q24 4 15 16Z',skin,'#914e60',3.5)
  stroke('M-20 -22 L-12 -13 M-4 -28 L1 -18 M11 -24 L14 -17','#dc928a',3)
  draw('M-18 24 L26 12 L48 85 H-14Z',gy(20,80,hair,shadow),line,4)
  draw('M-17 10 Q-8 16 18 5 L29 27 Q13 42 -19 35Z',paper,line,4)
  stroke('M-12 25 Q4 28 20 19',pale,5)
  dot(12,24,4,sky)
 }))
 asset('dew',4,()=>{
  path('M213 202 Q227 217 216 222 Q200 225 213 202Z',gy(203,223,'#fff','#82c6f8'),'#6898c9',2)
  dot(211,216,2.3,'white')
 })
}
// Preserve the characteristic lip curve through all nine speech levels.
function expressionLips(){
 for(const kind of ['timid','purse','grin','tremble']){
  for(let n=0;n<=8;n++)asset(kind+n,3,()=>grp(210,325,.065,1,1,()=>{
   const v=n/8
   const top={
    timid:'M-12 3 Q-7 -2 -2 2 Q3 6 11 1',
    purse:'M-10 2 Q-5 -5 0 0 Q6 -5 10 2',
    grin:'M-19 -3 Q-3 7 17 -6',
    tremble:'M-15 -1 Q-10 6 -4 4 Q0 2 5 4 Q10 6 15 -1'
   }[kind]
   const bottom=4+14*v
   if(!n){
    stroke(top,lips,3.6)
    if(kind==='purse')stroke('M-5 7 Q0 10 5 7','#cc7272',3)
    return
   }
   const w=kind==='grin'?17:10
   const d=top+' C'+w+' '+bottom+' '+(-w)+' '+bottom+' '+top.slice(1).split(' Q')[0]+'Z'
   path(d,gy(0,bottom,'#9a4458','#ff9196'),lips,3.5)
  }))
 }
}
function create(){
 asset('back',5,()=>art(()=>back(0)))
 asset('body',0,()=>art(collar))
 asset('curl',1,()=>art(()=>curl(0)))
 asset('cap',1,()=>art(()=>lace(0)))
 asset('face',0,()=>art(face))
 asset('hair',1,()=>art(()=>fringe(0)))
 for(let side of [-1,1]){
  let label=side<0?'L':'R',x=side<0?160:264,y=side<0?280:290
  const add=(n,f)=>asset(label+n,2,f)
  add('brow',()=>grp(side<0?177:258,side<0?239:247,side*.22,1,1,()=>stroke('M-8 0 Q0 -2 9 0','#dba5a7',4)))
  // Neutral, upward, and horizontal gaze. All use the same eyelid geometry.
  for(let i=-4;i<=4;i++){
   add('up'+i,()=>eye(side,0,i*1.52,-4.5))
   add('side'+i,()=>eye(side,0,i*1.52,0))
  }
  for(let i=-2;i<=2;i++)add('read'+i,()=>eye(side,.16,i*3-side*2,7))
  for(let i=1;i<=9;i++)add('lid'+i,()=>eye(side,i/9,0,0))
  add('happy',()=>grp(x,y+3,.11,1,1,()=>stroke('M-25 0 Q0 -27 25 0',outline,10)))
  add('heart',()=>heart(x,y+3,29,side*.2,'#ffa5b0','#a64e5e'))
  add('sleep',()=>grp(x,y+3,.04,1,1,()=>stroke('M-24 0 Q0 8 24 0',ink,10)))
  add('wide',()=>grp(x,y+6,.13,1,1,()=>{
   dot(0,0,26.4,'#263562');dot(0,0,21.3,gy(-21,20,'#566194','#7d99d4'))
   dot(-6,-12,6.3,'#fff');dot(3,-1,9,'#fff');dot(0,15,5.8,'#d3f0ff')
   stroke('M-28 -23 Q0 -46 28 -25',outline,8)
  }))
  specialEyes(add,x,y,side)
  add('mad',()=>grp(x-side*9,y-5,-.265*side,1,1,()=>{
    oval(0,-1,16.4,18.4,outline);stroke('M-25 -12 h48',outline,10)
  }))
  if(side<0)add('wink',()=>grp(168,283,.08,1,1,()=>stroke('M-20 -17 Q9 -14 26 1 Q-2 -1 -19 7',outline,9.5)))
  asset(label+'tear',4,()=>grp(side<0?147:271,side<0?304:312,side*.13,1,1,()=>{
   path('M-3 -3 C-24 2 -13 16 -11 33 Q-10 49 0 40 C4 34 -6 9 5 7 Q21 6 17 -1 Q13 -5 -3 -3Z',gy(0,40,'#d5f1ff','#8cc9f1'),'#6185ae',2.7)
   path('M-14 -3 Q-1 -9 13 -3 Q27 4 12 9 Q6 7 -8 7 Q-19 5 -14 -3Z','#b3dafa','#6387ab',2)
   oval(5,0,7.5,2.6,'#fff');oval(-5,34,2.5,4,'#e5f8ff')
  }))
 }
 asset('small',3,()=>stroke('M207 329 q3 -2 6 1',lips,3.5))
 asset('smile',3,()=>stroke('M191 324 Q210 339 229 325',lips,4))
 asset('laugh',3,()=>mouth(213,326,1,1,false))
 asset('oh',3,()=>mouth(209,330,1,1,true))
 asset('sad',3,()=>stroke('M192 329 Q210 308 230 331',lips,4))
 asset('puff',3,()=>stroke('M194 322 Q210 301 228 324 M245 305 Q235 319 242 334',lips,3.8))
 asset('pink',4,()=>{cheek(146,319,.75,0,-1);cheek(275,319,.75,0,1)})
 asset('dot',4,()=>dot(213,213,9.45,'#50659e'))
 asset('star',4,()=>shine(213,213,21,'#ffdb6c'))
 asset('love',4,()=>heart(213,213,21,0,'#fb7fa4'))
 asset('Z',4,()=>grp(213,213,-.04,1,1,()=>path('M-13 -14 H12 V-8 L-4 10 H12 V16 H-14 V10 L3 -8 H-13Z','#445991')))
 asset('bang',4,()=>grp(213,213,0,1,1,()=>draw('M-9 -32 H9 L6 9 H-6Z M-8 15 H8 V31 H-8Z','#ff5f63','#fff4ee',3.2)))
 asset('anger',4,()=>{for(let j=0;j<4;j++)grp(213,213,j*pi/2,1,1,()=>stroke('M0 -6 C-15 -10 -10 -35 0 -35 C12 -35 14 -10 0 -6Z','#f0535d',5.4))})
 expressionProps()
 // Each speaking mouth has the same origin. The upper lip stays nearly still.
 for(let n=0;n<=8;n++)asset('talk'+n,3,()=>grp(210,325,.06,1,1,()=>{
  if(!n){stroke('M-16 -1 Q0 10 16 -1',lips,3.9);return}
  const q=n/8,rx=16+1.9*q,top=-1-3*q,chin=5+13*q
  const d='M'+(-rx)+' '+top+' Q0 '+(10-16*q)+' '+rx+' '+top+
    ' C'+(rx+1)+' '+(chin*.51)+' 9 '+chin+' 0 '+chin+
    ' C-9 '+chin+' '+(-rx-1)+' '+(chin*.51)+' '+(-rx)+' '+top+'Z'
  path(d,gy(-6,chin,'#ad515e','#e77d8a'))
  clip(d,()=>oval(1,chin+1,13,chin*.56,'#ff9fa5'))
  stroke(d,lips,3.45)
 }))
 // Same crop and upper-lip anchor as talk0..8. Keep a round or downturned
 // contour across the whole vowel, so even a quiet pause retains its expression.
 for(const kind of ['round','down'])for(let n=0;n<=8;n++)asset(kind+n,3,()=>grp(210,325,.065,1,1,()=>{
   const v=n/8,soft=kind==='round'
   if(!n){stroke(soft?'M-7 3 Q0 2 7 3':'M-15 6 Q-1 -6 15 6',lips,3.7);return}
   const r=soft?8+5.3*v:15.7+1.2*v,top=soft?2-8*v:-1-4*v,bot=soft?3+15*v:2+14*v
   const d=soft?
     'M0 '+top+' C'+(r*1.36)+' '+top+' '+(r*1.33)+' '+bot+' 0 '+bot+' C'+(-r*1.33)+' '+bot+' '+(-r*1.36)+' '+top+' 0 '+top+'Z':
     'M'+(-r)+' 6 Q-3 '+(top*2-5)+' '+r+' 6 C'+(r-2)+' '+(bot+5)+' 4 '+bot+' 0 '+bot+' C-4 '+bot+' '+(-r+2)+' '+(bot+5)+' '+(-r)+' 6Z'
   path(d,gy(top,bot,'#aa5360','#df7882'))
   clip(d,()=>oval(1,bot+1,r*.86,(bot-top)*.46,'#ffa1aa'))
   stroke(d,lips,3.6)
 }))
 // Flat, clipped delivery for the deadpan expression.
 for(let n=0;n<=8;n++)asset('deadpan'+n,3,()=>grp(210,325,.055,1,1,()=>{
  if(!n){stroke('M-19 0 H19',lips,4);return}
  const h=n*1.5
  draw('M-17 -2 H17 Q18 '+h+' 12 '+h+' H-12 Q-18 '+h+' -17 -2Z',gy(-2,h,'#863c54','#f19398'),lips,3)
 }))
 expressionLips()
 readingKit()
 return parts
}
module.exports=create
