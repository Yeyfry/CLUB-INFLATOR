'use strict';
/* ---------- parámetros ---------- */
const DEF={level:50,mode:0,input:0,output:0,ceiling:0,curve:0,mix:100,split:0,bypass:0,os:0};
const PRESETS=[
 ['DEFAULT',{}],
 ['CLUB MASTER',{level:62,input:1.5,output:-1,ceiling:-0.3,curve:8,os:2}],
 ['LOUD & PROUD',{level:100,input:3,output:-0.5,ceiling:-0.3,curve:20,os:2}],
 ['DRUM BUS PUNCH',{level:75,input:2,output:-1,curve:25,mix:80,os:1}],
 ['DEMBOW BODY',{level:80,mode:1,input:2.5,output:-1.5,ceiling:-0.3,curve:15,split:1,os:1}],
 ['VOCAL PRESENCE',{level:55,curve:-15,output:-1,mix:85,os:1}],
 ['808 THICKENER',{level:90,mode:1,input:3,output:-2,curve:35,os:2}],
 ['WARM GLUE',{level:45,mode:1,curve:-10,mix:90,os:1}],
 ['PARALLEL CRUSH',{level:100,input:9,output:-3,curve:40,mix:35,os:2}],
 ['GENTLE LIFT',{level:30,curve:-30,ceiling:-0.3,os:1}]];
let P={...DEF},presetName='DEFAULT';
const undo=[],redo=[];
const snap=()=>JSON.stringify([P,presetName]);
function mark(){const s=snap();if(undo[undo.length-1]!==s){undo.push(s);if(undo.length>100)undo.shift();}redo.length=0;}
function restore(s){[P,presetName]=JSON.parse(s);push();}
function doUndo(){const s=undo.pop();if(s){redo.push(snap());restore(s);}}
function doRedo(){const s=redo.pop();if(s){undo.push(snap());restore(s);}}

/* ---------- temas y geometría (mismas medidas que Source/gui/Skin.h) ---------- */
const W=864,H=1152;
const TH=[
 {txt:'#f9bcd8',scr:'#eda9c6',grid:'rgba(214,92,146,',curve:'#ff5fb4',glow:'rgba(255,60,160,',ghost:'rgba(255,190,220,',ptr:'#c22573',
  f0:'#ff4fae',f1:'#ff9aa8',hot:'#ff45b0',hotD:'#4a1626',ring:'#ff4fa6',segOn:'#b03b6c',osLed:'#ff3b62',tri:'#ff7fbe',box:'#240a18',val:'#ffffff'},
 {txt:'#d3d5d6',scr:'#c3d3d8',grid:'rgba(120,150,160,',curve:'#b8d2dc',glow:'rgba(120,190,215,',ghost:'rgba(190,215,225,',ptr:'#1d1f20',
  f0:'#ff9a2e',f1:'#c95cff',hot:'#ff5a3c',hotD:'#4a1d14',ring:'#58d02f',segOn:'#7d868b',osLed:'#ff4a44',tri:'#d5d7d8',box:'#1b1d1f',val:'#ffffff'}];
const KN={input:{x:269,y:269.5,r:45,c:29,lab:[269,339],min:-12,max:12,u:' dB',name:'INPUT',d:1},
 output:{x:431.6,y:269.5,r:45,c:29,lab:[431.6,339],min:-12,max:12,u:' dB',name:'OUTPUT',d:1},
 ceiling:{x:589,y:271.5,r:36,c:23,lab:[589,339],min:-12,max:0,u:' dB',name:'CEILING',d:1},
 curve:{x:139.2,y:1041,r:35,c:23,lab:[139.2,1103],min:-50,max:50,u:'',name:'CURVE',d:0},
 mix:{x:286.3,y:1041.5,r:35,c:23,lab:[286.3,1103],min:0,max:100,u:' %',name:'EFFECT / MIX',d:0}};
const FD={x0:247,x1:605.5,y:883};
const fmt=(k,v)=>{const n=KN[k],s=v.toFixed(n.d);return((n.min<0&&v>0?'+':'')+(Number(s)===0?(0).toFixed(n.d):s))+n.u;};

const cv=document.getElementById('rack'),g=cv.getContext('2d');
const IM={};let hover=null,drag=null,pop=null,curveFront=false,animOn=true,labelT={};
let mBlend=0,lever=0,sq=50,sqV=0,byp=0;
const M={il:-80,ir:-80,ol:-80,or:-80,pil:-80,pir:-80,pol:-80,por:-80,clip:0,osClip:0,e1:0,e2:0};

/* ---------- utilidades ---------- */
const lerp=(a,b,t)=>a+(b-a)*t,clamp=(v,a,b)=>v<a?a:v>b?b:v;
function font(px,b){return`${b?600:500} ${px}px ClubPanel,"Roboto Condensed","Arial Narrow",sans-serif`;}
function text(s,x,y,px,col,al='center',b=0){g.font=font(px,b);g.textAlign=al;g.textBaseline='middle';g.fillStyle=col;g.fillText(s,x,y+px*.045);}
function rr(x,y,w,h,r){g.beginPath();g.roundRect(x,y,w,h,r);}
function led(x,y,r,col,on){
  let q=g.createRadialGradient(x,y,r*.2,x,y,r+2.6);q.addColorStop(0,'#0008');q.addColorStop(.75,'#000a');q.addColorStop(1,'#0000');g.fillStyle=q;g.beginPath();g.arc(x,y,r+2.6,0,7);g.fill();
  if(on>0){q=g.createRadialGradient(x,y,0,x,y,r*3.4);q.addColorStop(0,col+'aa');q.addColorStop(1,col+'00');g.globalAlpha=on;g.fillStyle=q;g.beginPath();g.arc(x,y,r*3.4,0,7);g.fill();g.globalAlpha=1;}
  g.fillStyle='#191512';g.beginPath();g.arc(x,y,r,0,7);g.fill();
  g.globalAlpha=.26+.74*on;g.fillStyle=col;g.beginPath();g.arc(x,y,r*.93,0,7);g.fill();g.globalAlpha=1;
  q=g.createRadialGradient(x-r*.25,y-r*.3,0,x,y,r);q.addColorStop(0,`rgba(255,255,255,${.22+.66*on})`);q.addColorStop(.45,`rgba(255,255,255,${.04+.18*on})`);q.addColorStop(1,'rgba(0,0,0,.42)');
  g.fillStyle=q;g.beginPath();g.arc(x,y,r*.93,0,7);g.fill();}

/* ---------- curva de transferencia real ---------- */
function transfer(x,cu,lv,mx,mo,ce){const a=shapeA(x,polyA(cu)),u=Math.min(x,1),b=u*Math.sqrt((1+warmH(cu))/(1+warmH(cu)*u*u));
  const f=lerp(a,b,mo);const wet=u+lv*(f-u);return Math.min(lerp(x,wet,mx),ce);}

/* ---------- pintado ---------- */
function paintScreen(T,t){
  const X0=227,X1=638,Y0=426,Y1=726,w=X1-X0,h=Y1-Y0,TOP=Math.pow(10,2/20);
  text('CLUB INFLATOR ENGINE',432,405,18.3,T.scr,'center',1);
  g.lineWidth=1;const db=[[2,'+2'],[0,'0'],[-3,'-3'],[-6,'-6'],[-12,'-12']];
  const yy=a=>Y1-a/TOP*h;
  g.strokeStyle=T.grid+(P.mode?'.20)':'.17)');g.beginPath();
  if(P.mode){for(let i=1;i<12;i++){const x=X0+w*i/12;g.moveTo(x,Y0);g.lineTo(x,Y1);}}
  else for(let q=0;q<4;q++)for(let k=2;k<10;k++){const x=X0+w*(q+Math.log10(k))/4;g.moveTo(x,Y0);g.lineTo(x,Y1);}
  g.stroke();g.strokeStyle=T.grid+'.42)';g.beginPath();
  for(let q=1;q<4;q++){const x=X0+w*q/4;g.moveTo(x,Y0);g.lineTo(x,Y1);}
  for(const[d]of db){const y=yy(Math.pow(10,d/20));g.moveTo(X0,y);g.lineTo(X1,y);}g.stroke();
  g.strokeStyle=T.grid+'.62)';g.strokeRect(X0,Y0,w,h);
  for(const[d,s]of db)text(s,X0-6,yy(Math.pow(10,d/20)),12,T.scr,'right');
  text('-∞',X0,738,12.5,T.scr);text('25%',X0+w/4,738,12.5,T.scr);text('50%',X0+w/2,738,12.5,T.scr);text('75%',X0+w*.75,738,12.5,T.scr);text('0 dB',X1,738,12.5,T.scr);
  const lv=P.level/100,mx=P.mix/100,ce=Math.pow(10,P.ceiling/20),F=(x,cu=P.curve,l=lv)=>transfer(x,cu,l*(1-byp),mx,mBlend,lerp(ce,2,byp));
  g.save();g.beginPath();g.rect(X0,Y0,w,h);g.clip();
  g.setLineDash([3,4]);g.strokeStyle=T.ghost+'.30)';g.beginPath();g.moveTo(X0,Y1);g.lineTo(X1,yy(1));g.stroke();g.setLineDash([]);
  g.strokeStyle=T.ghost+'.17)';g.lineWidth=.9;
  for(let c=-50;c<=50;c+=12.5){g.beginPath();for(let i=0;i<=40;i++){const x=i/40;g.lineTo(X0+x*w,yy(F(x,c)));}g.stroke();}
  const curve=()=>{g.beginPath();for(let i=0;i<=120;i++){const x=i/120;g.lineTo(X0+x*w,yy(F(x)));}
    g.lineJoin='round';g.strokeStyle=T.glow+'.16)';g.lineWidth=11;g.stroke();g.strokeStyle=T.glow+'.28)';g.lineWidth=6;g.stroke();g.strokeStyle=T.curve;g.lineWidth=2.6;g.stroke();g.strokeStyle='rgba(255,255,255,.45)';g.lineWidth=.9;g.stroke();};
  const dots=()=>{for(const e of[M.e2,M.e1]){const x=clamp(e,0,1);if(x<.01)continue;const px=X0+x*w,py=yy(F(x));g.fillStyle=T.glow+'.35)';g.beginPath();g.arc(px,py,9,0,7);g.fill();g.fillStyle=T.curve;g.beginPath();g.arc(px,py,5.6,0,7);g.fill();g.fillStyle='#fff';g.beginPath();g.arc(px,py,3,0,7);g.fill();}};
  if(!curveFront){curve();}
  g.restore();sandwich(t);
  g.save();g.beginPath();g.rect(X0,Y0,w,h);g.clip();if(curveFront)curve();dots();g.restore();}

/* sándwich: misma pose que Source/gui/ScreenView.cpp */
function sandwich(t){
  const v=sq/100,up=v<.5?1-v*2:0,dn=v>.5?v*2-1:0;
  const th=(13*up-8.5*dn)*Math.PI/180,sy=1+.03*up-.20*dn,sx=1-.015*up+.07*dn,k=.94/3;
  const pump=1-.018*M.e1*(byp<.5?1:0);
  g.save();g.translate(432.5,694);g.scale(k*sx,k*sy*pump);g.translate(-427.5,-697);
  g.globalCompositeOperation='lighter';const q=g.createRadialGradient(427,440,120,427,440,520);const a=.20+.16*v;q.addColorStop(0,`rgba(255,130,30,${a})`);q.addColorStop(.55,`rgba(255,110,20,${a*.42})`);q.addColorStop(1,'rgba(255,100,10,0)');g.fillStyle=q;g.fillRect(-200,-150,1255,1130);g.globalCompositeOperation='source-over';
  g.save();g.translate(757,255);g.rotate(th);g.translate(-757,-255);g.drawImage(IM.bread,0,0);g.restore();
  g.drawImage(IM.filling,0,0);g.restore();}

function paintKnob(k,T){const n=KN[k],v=P[k],a=(-150+300*(v-n.min)/(n.max-n.min))*Math.PI/180,sc=n.c/29;
  g.save();g.translate(n.x,n.y);g.rotate(a);g.lineCap='butt';
  g.strokeStyle='rgba(255,255,255,.92)';g.lineWidth=1.8*Math.max(sc,.85);g.beginPath();g.moveTo(0,-n.c-12.5*sc);g.lineTo(0,-n.c-3*sc);g.stroke();
  g.strokeStyle='rgba(255,255,255,.35)';g.lineWidth=5.2*sc;g.beginPath();g.moveTo(.6,-n.c+1.8*sc);g.lineTo(.6,-n.c+18*sc);g.stroke();
  g.strokeStyle=T.ptr;g.lineWidth=3.8*sc;g.beginPath();g.moveTo(0,-n.c+2*sc);g.lineTo(0,-n.c+18*sc);g.stroke();g.restore();
  const show=labelT[k]>performance.now()||hover===k||drag&&drag.k===k;
  text(show?fmt(k,v):n.name,n.lab[0],n.lab[1],17,show?T.val:T.txt,'center',1);}

function meter(cx,l,r,pl,pr,T){const top=405.6,step=37.72,labs=[6,3,0,-3,-6,-12,-18,-24,-36,-60];
  const y=d=>{if(d>=6)return top;for(let i=0;i<9;i++)if(d>=labs[i+1])return top+step*(i+(labs[i]-d)/(labs[i]-labs[i+1]));return 1e4;};
  text('L',cx-21.3,387,14,'#d9dcdd');text('R',cx+21.3,387,14,'#d9dcdd');
  labs.forEach((d,i)=>text(d>0?'+'+d:''+d,cx,top+step*i,13,'#dfe2e3'));
  [[cx-21.3,l,pl],[cx+21.3,r,pr]].forEach(([x,v,p])=>{const yv=y(v),yp=y(p);
    for(let i=0;i<=41;i++){const sy=top-2+i*8.29,f=i/41*9;const col=f<1?T.hot:f<3?'#ffb52e':f<3.3?'#c8d23c':'#3fe05e';const on=sy+2>=yv,pk=p>-60&&Math.abs(sy+2-yp)<4.15;
      if(on||pk){g.fillStyle=col+'38';g.fillRect(x-8,sy-1.8,16,9);g.fillStyle=col;g.fillRect(x-6,sy,12,5.4);g.fillStyle='rgba(255,255,255,.28)';g.fillRect(x-6,sy,12,1.8);}
      else{g.fillStyle=f<1?T.hotD:f<3?'#33260f':f<3.3?'#2a2d12':'#12291a';g.fillRect(x-6,sy,12,5.4);}}});}

const TB={preset:[133,126,266,26],a:[450,127,30,24],b:[480,127,30,24],undo:[537,127,30,24],redo:[567,127,30,24],reset:[605,127,29,24],menu:[634,127,31,24],gear:[692,127,29,24]};
function icon(k,x,y,c){g.save();g.translate(x,y);g.strokeStyle=c;g.fillStyle=c;g.lineWidth=1.8;g.lineCap='round';g.lineJoin='round';g.beginPath();
  if(k==='undo'||k==='redo'){if(k==='redo')g.scale(-1,1);g.moveTo(-3,-6.5);g.lineTo(-6.5,-3);g.lineTo(-3,.5);g.moveTo(-6.5,-3);g.lineTo(2.5,-3);g.arc(2.5,.9,3.9,-Math.PI/2,Math.PI/2);g.lineTo(-2.5,4.8);g.stroke();}
  if(k==='reset'){g.arc(0,.4,6,.25,-.9+0,false);g.stroke();g.beginPath();g.moveTo(6.6,-6.4);g.lineTo(6.6,-1.6);g.lineTo(1.8,-2.4);g.closePath();g.fill();}
  if(k==='menu'){for(const d of[-5,0,5]){g.moveTo(-6.5,d);g.lineTo(6.5,d);}g.stroke();}
  if(k==='gear'){for(let i=0;i<8;i++){g.save();g.rotate(i*Math.PI/4);g.fillRect(-1.7,-7.6,3.4,4);g.restore();}g.arc(0,0,5.4,0,7);g.moveTo(2.4,0);g.arc(0,0,2.4,0,7,true);g.fill('evenodd');}
  g.restore();}
function toolbar(T){
  text('PRESET:',68,139,15,'#c9cccd','left');
  const box=([x,y,w,h],f,hov)=>{rr(x,y,w,h,3);g.fillStyle=f;g.fill();g.strokeStyle=hov?'#ffffff55':'#ffffff14';g.lineWidth=1;g.stroke();};
  box(TB.preset,T.box,hover==='preset');text(presetName,142,139,15,'#eceeee','left');g.fillStyle=T.tri;g.beginPath();g.moveTo(381,135.4);g.lineTo(392,135.4);g.lineTo(386.5,143.6);g.fill();
  box([450,127,60,24],'#26292a');rr(P.mode?480:450,127,30,24,3);g.fillStyle=T.segOn;g.fill();
  text('A',465,139,15,P.mode?'#8b8f91':'#fff','center',1);text('B',495,139,15,P.mode?'#fff':'#8b8f91','center',1);
  for(const x of[524,679]){g.fillStyle='#0008';g.fillRect(x,127,1,24);g.fillStyle='#fff1';g.fillRect(x+1,127,1,24);}
  box([537,127,60,24],'#2b2e2f');box([605,127,60,24],'#2b2e2f');box(TB.gear,'#2b2e2f');
  g.fillStyle='#0006';g.fillRect(566.5,128,1,22);g.fillRect(634,128,1,22);
  for(const k of['undo','redo','reset','menu','gear']){const b=TB[k],dis=k==='undo'&&!undo.length||k==='redo'&&!redo.length;icon(k,b[0]+b[2]/2,139,dis?'#5d6163':hover===k?'#fff':'#c9cccd');}
  box([731,127,67,24],'#1a1c1d');text((SR/1000).toFixed(1)+' kHz',764.5,139,14.5,'#e2e4e4');}

function paint(t){
  const T=TH[P.mode];g.setTransform(cv.width/W,0,0,cv.height/H,0,0);g.imageSmoothingQuality='high';
  g.globalAlpha=1;g.drawImage(mBlend<1?IM.a:IM.b,0,0,W,H);if(mBlend>0&&mBlend<1){g.globalAlpha=mBlend;g.drawImage(IM.b,0,0,W,H);g.globalAlpha=1;}
  toolbar(T);const s=(x,y,z,al)=>text(z,x,y,13.5,T.txt,al);
  s(269,205.5,'0');s(431.6,205.5,'0');s(221,320,'-12dB');s(319.5,320,'+12dB');s(383,320,'-12dB');s(482,320,'+12dB');s(539,320,'-12dB');s(638,320,'0dB');
  s(139.2,985.5,'0');s(103,1082.5,'-50');s(177,1082.5,'+50');s(249.5,1082.5,'0%');s(329,1082.5,'100%');
  text('CLIP',664,252,14.5,T.txt);led(664,271.5,6.2,'#ff2a2a',M.clip);
  if(byp>0){g.globalAlpha=byp;const q=g.createRadialGradient(748,198,1,752,203,17);q.addColorStop(0,'#5c7a55');q.addColorStop(1,'#14200f');g.fillStyle=q;g.beginPath();g.arc(752,203,16.6,0,7);g.fill();g.globalAlpha=1;}
  for(const k in KN)paintKnob(k,T);
  meter(122,M.il,M.ir,M.pil,M.pir,T);meter(741,M.ol,M.or,M.pol,M.por,T);
  paintScreen(T,t);
  /* fader */
  const fx=lerp(FD.x0,FD.x1,P.level/100);g.save();rr(238.5,877.4,374,9.4,4.7);g.clip();
  if(fx>240){const q=g.createLinearGradient(238,0,612,0);q.addColorStop(0,T.f0);q.addColorStop(1,T.f1);g.fillStyle=q;g.fillRect(238,877,fx-238,10.4);const z=g.createLinearGradient(0,877,0,887);z.addColorStop(0,'rgba(0,0,0,.45)');z.addColorStop(.35,'rgba(255,255,255,.35)');z.addColorStop(.6,'rgba(255,255,255,.2)');z.addColorStop(1,'rgba(0,0,0,.35)');g.fillStyle=z;g.fillRect(238,877,fx-238,10.4);}g.restore();
  g.save();g.shadowColor='rgba(0,0,0,.65)';g.shadowBlur=9*cv.width/W;g.shadowOffsetY=5*cv.width/W;g.drawImage(IM.fader,fx-50.3,852,101,62);g.restore();
  if(hover==='level'||drag&&drag.k==='level'||labelT.level>performance.now()){rr(fx-27,836,54,19,4);g.fillStyle='rgba(18,18,20,.92)';g.fill();text(P.level.toFixed(0)+' %',fx,845.5,13.5,'#fff');}
  /* fila inferior */
  s(390.5,992,'OFF');s(472.5,992,'ON');led(390.5,1012,5.8,'#6fae5a',P.split?0:.75);led(472.5,1012,5.8,'#ffb93a',P.split?1:0);
  s(386.5,1049.5,'OFF');s(473.5,1049.5,'ON');text('BAND SPLIT',431.7,1103,17,T.txt,'center',1);
  g.save();g.translate(431.6,1048.6);g.rotate(lerp(62,-62,lever)*Math.PI/180);const st=1-.22*Math.sin(Math.PI*lever);g.scale(1,st);g.shadowColor='rgba(0,0,0,.6)';g.shadowBlur=5*cv.width/W;g.shadowOffsetY=3*cv.width/W;g.drawImage(IM.lever,-13.2,-18.6,28,54);g.restore();
  text('BYPASS',572.5,1103,17,T.txt,'center',1);
  for(const[wd,al]of[[7,.18],[3.4,1]]){g.globalAlpha=(.24+.76*byp)*al;g.strokeStyle=T.ring;g.lineWidth=wd;g.beginPath();g.arc(572.6,1047,23.2,0,7);g.stroke();}
  g.globalAlpha=byp;g.strokeStyle='#ffffff99';g.lineWidth=1;g.beginPath();g.arc(572.6,1047,23.2,0,7);g.stroke();g.globalAlpha=1;
  text('OVERSAMPLING',710,1103,17,T.txt,'center',1);['1x','2x','4x'].forEach((q,i)=>{s([665,695,725][i],992,q);if(i<2)s([680,710][i],992,'/');led([665,695,725][i],1012,5.8,P.os===i?T.osLed:'#8a7a35',P.os===i?1:.1);});
  s(758,992,'CLIP');led(758,1012,5.8,'#ff2a2a',M.osClip);
  if(drag&&drag.k==='osb'){rr(684,1035,52,26,4);g.fillStyle='#0007';g.fill();}
}

/* ---------- interacción ---------- */
const HIT=[...Object.keys(TB).map(k=>[k,...TB[k]]),['level',204,846,444,66],['split',398,1000,68,88],['split',372,980,122,32],['bypass',538,1012,70,70],['osb',678,1030,64,38],['os0',653,982,24,42],['os1',683,982,24,42],['os2',713,982,24,42],['clip',645,242,40,42],['screen',196,384,460,368]];
function pos(e){const r=cv.getBoundingClientRect();return[(e.clientX-r.left)*W/r.width,(e.clientY-r.top)*H/r.height];}
function hit(x,y){for(const k in KN){const n=KN[k];if(Math.hypot(x-n.x,y-n.y)<n.r+9||Math.abs(x-n.lab[0])<48&&Math.abs(y-n.lab[1])<11)return k;}
  for(const[k,a,b,w,h]of HIT)if(x>=a&&x<=a+w&&y>=b&&y<=b+h)return k;return null;}
const rng=k=>k==='level'?[0,100]:[KN[k].min,KN[k].max];
function setV(k,v){const[a,b]=rng(k);P[k]=clamp(v,a,b);labelT[k]=performance.now()+900;push();}
let lastTap=0,lastK='';
cv.addEventListener('pointerdown',e=>{closePop();const[x,y]=pos(e),k=hit(x,y);if(!k)return;e.preventDefault();cv.setPointerCapture(e.pointerId);cv.focus();
  const now=performance.now(),dbl=k===lastK&&now-lastTap<320;lastTap=now;lastK=k;
  if(KN[k]||k==='level'){mark();if(dbl){setV(k,DEF[k]);return;}
    if(k==='level'){const fx=lerp(FD.x0,FD.x1,P.level/100);if(Math.abs(x-fx)>44)setV(k,(x-FD.x0)/(FD.x1-FD.x0)*100);}
    drag={k,x,y,v:P[k]};return;}
  if(k==='a'||k==='b'){const m=k==='b'?1:0;if(P.mode!==m){mark();P.mode=m;push();}}
  else if(k==='split'){mark();P.split^=1;push();}else if(k==='bypass'){mark();P.bypass^=1;push();}
  else if(k==='osb'){mark();P.os=(P.os+1)%3;push();drag={k};}else if(/^os\d/.test(k)){mark();P.os=+k[2];push();}
  else if(k==='undo')doUndo();else if(k==='redo')doRedo();else if(k==='reset'){mark();P={...DEF,mode:P.mode};presetName='DEFAULT';push();}
  else if(k==='clip'){M.clip=0;M.osClip=0;}
  else if(k==='preset')openPop(133,153,266,[...PRESETS.map(([n,p])=>[n,()=>{mark();P={...DEF,...p};presetName=n;push();},presetName===n]),...userPresets()]);
  else if(k==='menu')openPop(560,153,220,[['Guardar preset (.json)',savePreset],['Cargar preset (.json)',()=>document.getElementById('pf').click()],['Copiar ajustes',()=>navigator.clipboard&&navigator.clipboard.writeText(JSON.stringify(P)).catch(()=>{})]]);
  else if(k==='gear')openPop(560,153,220,[['Curva delante del sándwich',()=>curveFront=!curveFront,curveFront],['Animar el sándwich',()=>animOn=!animOn,animOn]]);
});
cv.addEventListener('pointermove',e=>{const[x,y]=pos(e);if(drag&&drag.k!=='osb'){const f=e.shiftKey?.2:1,[a,b]=rng(drag.k);
    if(drag.k==='level')setV('level',drag.v+(P.level-P.level)+(x-drag.x)/(FD.x1-FD.x0)*100*f);else setV(drag.k,drag.v+((drag.y-y)+(x-drag.x)*.5)*(b-a)/190*f);return;}
  hover=hit(x,y);cv.style.cursor=hover==='level'?'ew-resize':KN[hover]?'ns-resize':hover&&hover!=='screen'?'pointer':'default';});
const end=()=>{drag=null;};cv.addEventListener('pointerup',end);cv.addEventListener('pointercancel',end);cv.addEventListener('pointerleave',()=>hover=null);
cv.addEventListener('wheel',e=>{const k=hit(...pos(e));if(KN[k]||k==='level'){e.preventDefault();mark();const[a,b]=rng(k);setV(k,P[k]-Math.sign(e.deltaY)*(b-a)/(e.shiftKey?400:80));}},{passive:false});
cv.addEventListener('keydown',e=>{if((e.ctrlKey||e.metaKey)&&e.key.toLowerCase()==='z'){e.preventDefault();e.shiftKey?doRedo():doUndo();}
  if(e.key==='ArrowRight'||e.key==='ArrowUp'){e.preventDefault();mark();setV('level',P.level+1);}if(e.key==='ArrowLeft'||e.key==='ArrowDown'){e.preventDefault();mark();setV('level',P.level-1);}});
function openPop(x,y,w,items){closePop();const d=document.createElement('div');d.className='pop';d.style.cssText=`left:${x/W*100}%;top:${y/H*100}%;min-width:${w/W*100}%`;
  for(const[n,f,on]of items){const b=document.createElement('button');b.textContent=(on?'✓ ':'')+n;b.onclick=()=>{closePop();f();};d.append(b);}cv.parentNode.append(d);pop=d;}
function closePop(){if(pop){pop.remove();pop=null;}}
document.addEventListener('pointerdown',e=>{if(pop&&!pop.contains(e.target)&&e.target!==cv)closePop();});
const user=[];function userPresets(){return user.map(([n,p])=>[n,()=>{mark();P={...DEF,...p};presetName=n;push();},presetName===n]);}
function savePreset(){const a=document.createElement('a');a.href='data:application/json,'+encodeURIComponent(JSON.stringify({plugin:'CLUB-INFLATOR',params:P},null,1));a.download='club-inflator-preset.json';a.click();}
document.getElementById('pf').onchange=async e=>{const f=e.target.files[0];if(!f)return;try{const j=JSON.parse(await f.text()),p={...DEF};for(const k in DEF)if(typeof j.params[k]==='number')p[k]=j.params[k];mark();P=p;presetName=f.name.replace(/\.json$/,'').toUpperCase().slice(0,26);user.push([presetName,p]);push();}catch(_){status('Ese archivo no es un preset válido.');}e.target.value='';};

/* ---------- audio ---------- */
let SR=44100,ctx=null,node=null,src=null,loop=null,mode='sim',simPos=0,file=null;const sim=new ClubDSP(44100);sim.set(P);
const st=document.getElementById('status');const status=s=>st.textContent=s;
function push(){sim.set(P);if(node&&node.port)node.port.postMessage(P);else if(node&&node.dsp)node.dsp.set(P);}
function makeLoop(sr){const bpm=124,beat=60/bpm*sr,N=Math.round(beat*16),L=new Float32Array(N),R=new Float32Array(N);let seed=7;const rnd=()=>(seed=(seed*16807)%2147483647)/1073741823.5-1;
  const add=(at,len,f,pan=0)=>{at=Math.round(at);for(let i=0;i<len;i++){const v=f(i/sr),k=(at+i)%N;L[k]+=v*(1-Math.max(0,pan));R[k]+=v*(1+Math.min(0,pan));}};
  for(let b=0;b<16;b++){add(b*beat,.32*sr,t=>.62*Math.sin(2*Math.PI*(46*t+7.2*(1-Math.exp(-t*34))))*Math.exp(-t*8.5));
    add((b+.5)*beat,.07*sr,t=>.13*rnd()*Math.exp(-t*60),.2);add((b+.25)*beat,.03*sr,t=>.05*rnd()*Math.exp(-t*120),-.4);add((b+.75)*beat,.03*sr,t=>.06*rnd()*Math.exp(-t*110),.4);
    if(b%2)add(b*beat,.16*sr,t=>.24*rnd()*Math.exp(-t*26));}
  const bass=[43.65,43.65,51.91,38.89],ch=[[174.6,207.7,261.6,311.1],[174.6,207.7,261.6,349.2],[207.7,261.6,311.1,392],[155.6,196,233.1,293.7]];
  for(let b=0;b<4;b++){for(const o of[.5,1.5,2.5,3.25])add((b*4+o)*beat,.36*beat,t=>{const f=bass[b]*2;return .2*(Math.sin(2*Math.PI*f*t)+.4*Math.sin(4*Math.PI*f*t)+.2*Math.sin(6*Math.PI*f*t))*Math.min(1,t*200)*Math.exp(-t*5);});
    for(const o of[.75,2.25,3.5])ch[b].forEach((f,i)=>add((b*4+o)*beat,.42*sr,t=>{let v=0;for(let h=1;h<7;h++)v+=Math.sin(2*Math.PI*f*h*t*(1+.0012*(i-1.5)))/h;return .034*v*Math.min(1,t*300)*Math.exp(-t*7);},(i-1.5)*.35));}
  return[L,R];}
const worklet=`class X extends AudioWorkletProcessor{constructor(){super();this.d=new ClubDSP(sampleRate);this.n=0;this.port.onmessage=e=>this.d.set(e.data);}
process(i,o){const a=i[0],b=o[0],n=b[0].length;const z=this.z||(this.z=new Float32Array(n));this.d.process([a[0]||z,a[1]||a[0]||z],[b[0],b[1]||new Float32Array(n)],n);if(++this.n%8===0)this.port.postMessage(this.d.takeMeters());return true;}}registerProcessor('club',X);`;
async function initAudio(){if(ctx)return;ctx=new(window.AudioContext||window.webkitAudioContext)();SR=ctx.sampleRate;
  try{const u=URL.createObjectURL(new Blob([document.getElementById('dsp').textContent+'\n'+worklet],{type:'text/javascript'}));await ctx.audioWorklet.addModule(u);
    node=new AudioWorkletNode(ctx,'club',{outputChannelCount:[2]});node.port.onmessage=e=>feed(e.data);}
  catch(_){node=ctx.createScriptProcessor(1024,2,2);node.dsp=new ClubDSP(SR);node.onaudioprocess=e=>{const i=e.inputBuffer,o=e.outputBuffer;node.dsp.process([i.getChannelData(0),i.getChannelData(1)],[o.getChannelData(0),o.getChannelData(1)],1024);feed(node.dsp.takeMeters());};}
  node.connect(ctx.destination);push();}
let pend={il:0,ir:0,ol:0,or:0,clip:0,osClip:0};function feed(m){for(const k in m)pend[k]=Math.max(pend[k],m[k]);}
function stop(){if(src){try{src.stop();}catch(_){}src.disconnect();src=null;}mode='sim';bP.textContent='▶ Escuchar loop';bF.textContent='Probar con mi audio';}
async function play(buf,label){stop();await initAudio();await ctx.resume();src=ctx.createBufferSource();src.buffer=buf();src.loop=true;src.connect(node);src.start();mode='audio';status(label);}
const bP=document.getElementById('play'),bF=document.getElementById('file');
bP.onclick=async()=>{if(mode==='audio'){stop();status('Medidores en simulación silenciosa.');return;}
  await play(()=>{const[l,r]=makeLoop(ctx.sampleRate),b=ctx.createBuffer(2,l.length,ctx.sampleRate);b.copyToChannel(l,0);b.copyToChannel(r,1);return b;},'Sonando: loop de prueba procesado por CLUB-INFLATOR.');bP.textContent='■ Detener';};
bF.onclick=()=>document.getElementById('af').click();
document.getElementById('af').onchange=async e=>{const f=e.target.files[0];if(!f)return;try{await initAudio();const b=await ctx.decodeAudioData(await f.arrayBuffer());await play(()=>b,'Sonando: '+f.name);bP.textContent='■ Detener';}catch(_){status('No pude leer ese archivo de audio.');}e.target.value='';};

/* ---------- animación ---------- */
const dB=a=>a>1e-5?20*Math.log10(a):-100;let last=0;const sl=[makeLoop(44100)][0],o1=new Float32Array(4096),o2=new Float32Array(4096);
function frame(t){const dt=Math.min(.05,(t-last)/1000||.016);last=t;
  if(mode==='sim'){const n=Math.min(2205,Math.round(dt*44100)),a=new Float32Array(n),b=new Float32Array(n);for(let i=0;i<n;i++){a[i]=sl[0][simPos];b[i]=sl[1][simPos];simPos=(simPos+1)%sl[0].length;}sim.process([a,b],[o1,o2],n);feed(sim.takeMeters());}
  for(const k of['il','ir','ol','or']){const d=dB(pend[k]);M[k]=Math.max(d,M[k]-26*dt);const p='p'+k;if(d>=M[p]){M[p]=d;M['h'+p]=t+1100;}else if(t>M['h'+p])M[p]-=22*dt;}
  const e=Math.max(pend.il,pend.ir);M.e1=Math.max(Math.min(e,1),M.e1*Math.exp(-dt*7));M.e2+=(Math.min(e,1)*.45-M.e2)*Math.min(1,dt*5);
  M.clip=pend.clip?1:Math.max(0,M.clip-dt*1.6);M.osClip=pend.osClip?1:Math.max(0,M.osClip-dt*1.6);pend={il:0,ir:0,ol:0,or:0,clip:0,osClip:0};
  const ap=(v,to,r)=>Math.abs(to-v)<.002?to:v+(to-v)*Math.min(1,dt*r);mBlend=ap(mBlend,P.mode,12);lever=ap(lever,P.split,18);byp=ap(byp,P.bypass,18);
  if(animOn){for(let i=0;i<4;i++){const h=dt/4;sqV+=((P.level-sq)*190-sqV*19)*h;sq+=sqV*h;}sq=clamp(sq,-6,106);}else sq=50;
  paint(t);requestAnimationFrame(frame);}
function fit(){const r=cv.getBoundingClientRect(),d=Math.min(2,Math.max(1,devicePixelRatio||1)),w=Math.round(Math.min(1728,r.width*d));if(cv.width!==w){cv.width=w;cv.height=Math.round(w*H/W);}}
new ResizeObserver(fit).observe(cv);
(async()=>{for(const i of document.querySelectorAll('#art img')){await i.decode().catch(()=>{});IM[i.dataset.k]=i;}try{await document.fonts.load('500 16px ClubPanel');await document.fonts.load('600 16px ClubPanel');}catch(_){}fit();requestAnimationFrame(frame);})();
