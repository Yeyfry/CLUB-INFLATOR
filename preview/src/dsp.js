/* CLUB-INFLATOR - DSP de la vista previa.
   Mismas ecuaciones que Source/dsp/ClubShaper.h (C++). Se usa tanto en el
   AudioWorklet como en la simulación silenciosa de medidores. */
function polyA(curve){const c=curve;return{a:1+(c+50)/100,b:-c/50,c:(c-50)/100,d:0.0625-c/400+(c*c)/40000};}
function shapeA(x,k){let s=Math.abs(x);if(s>1)s=1;const s2=s*s,s3=s2*s;
  const y=k.a*s+k.b*s2+k.c*s3-k.d*(s2-2*s3+s2*s2);return x<0?-y:y;}
function warmH(curve){return 1.5*Math.pow(2,curve*0.03);}
function shapeB(x,h){if(x>1)x=1;else if(x<-1)x=-1;const x2=x*x;
  return x*Math.sqrt((1+h)/(1+h*x2))+0.08*x2*(1-x2);}
class ClubDSP{
  constructor(sr){this.sr=sr;
    this.p={level:50,mode:0,input:0,output:0,ceiling:0,curve:0,mix:100,split:0,bypass:0,os:0};
    this.s=null;this.os=-1;this.gate=1;this.wantOs=0;this.m={il:0,ir:0,ol:0,or:0,clip:0,osClip:0};this.dly=[new Float32Array(4096),new Float32Array(4096)];this.dw=0;this.byp=0;this.safe=1;this.setOs(0);}
  target(){const p=this.p,g=d=>Math.pow(10,d/20);
    return{gi:g(p.input),go:g(p.output),ce:g(p.ceiling),mx:p.mix/100,lv:p.level/100,cu:p.curve,mo:p.mode?1:0,sp:p.split?1:0};}
  set(p){Object.assign(this.p,p);this.wantOs=this.p.os|0;if(!this.s)this.s=this.target();}
  setOs(i){this.os=i;const f=this.f=1<<i;this.lat=i?32:0;const N=32*f;
    if(i){const h=this.h=new Float32Array(N+1);let sum=0;const fc=0.462/f;
      for(let n=0;n<=N;n++){const t=n-N/2,w=0.42-0.5*Math.cos(2*Math.PI*n/N)+0.08*Math.cos(4*Math.PI*n/N);
        h[n]=(t===0?2*fc:Math.sin(2*Math.PI*fc*t)/(Math.PI*t))*w;sum+=h[n];}
      for(let n=0;n<=N;n++)h[n]/=sum;}
    this.N=N;this.up=[0,1].map(()=>new Float32Array(64));this.R=N+9;this.dn=[0,1].map(()=>new Float32Array(2*this.R));this.ui=0;this.di=0;
    const c=hz=>1-Math.exp(-2*Math.PI*hz/(this.sr*f));
    this.c={lo:c(240),hi:c(2400),dc:c(8),air:c(1500),body:c(180)};this.st=[0,1].map(()=>({lo:0,hi:0,dc:0,air:0,body:0}));}
  /* una muestra (ya a frecuencia sobremuestreada) */
  core(x,s,z,kA,h){const c=this.c;let d=x*s.gi;
    if(d>1||d<-1){this.m.osClip=1;d=d>1?1:-1;}
    let delta=0;
    const sh=(kind)=>{const f=kind?(v=>shapeB(v,h)):(v=>shapeA(v,kA));let r=0;
      if(s.sp<1)r+=(1-s.sp)*(f(d)-d);
      if(s.sp>0){const lo=z.lo,hi=d-z.hi,mi=d-lo-hi;r+=s.sp*(f(lo)+f(mi)+f(hi)-d);}
      return r;};
    z.lo+=c.lo*(d-z.lo);z.hi+=c.hi*(d-z.hi);
    if(s.mo<1)delta+=(1-s.mo)*sh(0);
    if(s.mo>0){let b=sh(1);z.dc+=c.dc*(b-z.dc);b-=z.dc;z.air+=c.air*(b-z.air);z.body+=c.body*(b-z.body);
      delta+=s.mo*(0.25*b+0.75*z.air+0.2*z.body);}
    const wet=d+s.lv*delta;let y=(x+(wet-x)*s.mx)*s.go;
    if(y>s.ce){if(y>s.ce*1.0005)this.m.clip=1;y=s.ce;}else if(y<-s.ce){if(y<-s.ce*1.0005)this.m.clip=1;y=-s.ce;}
    return y;}
  process(inp,out,n){if(!this.s)this.s=this.target();const t=this.target(),s=this.s,k=1-Math.exp(-1/(0.012*this.sr)),m=this.m;
    const gs=1/(0.006*this.sr);
    for(let i=0;i<n;i++){
      for(const q in t){s[q]+=(t[q]-s[q])*k;if(Math.abs(t[q]-s[q])<1e-5)s[q]=t[q];}
      if(this.wantOs!==this.os){this.gate-=gs;if(this.gate<=0){this.gate=0;this.setOs(this.wantOs);this.hold=64;}}
      else if(this.hold>0)this.hold--;else if(this.gate<1)this.gate=Math.min(1,this.gate+gs);
      this.safe+=(1-this.safe)*this.sr**-1/0.03;const kA=polyA(s.cu),h=warmH(s.cu);this.byp+=((this.p.bypass?1:0)-this.byp)*k;if(Math.abs(this.byp-(this.p.bypass?1:0))<1e-4)this.byp=this.p.bypass?1:0;
      for(let c=0;c<2;c++){const x=inp[c][i];let y;const z=this.st[c];
        const a=Math.abs(x*s.gi);if(c?a>m.ir:a>m.il)c?m.ir=a:m.il=a;
        if(!this.os)y=this.core(x,s,z,kA,h);
        else{const f=this.f,N=this.N,H=this.h,u=this.up[c],D=this.dn[c];u[this.ui]=x;const R=this.R;
          for(let j=0;j<f;j++){let v=0;for(let q=0,r=this.ui;q*f+j<=N;q++){v+=H[q*f+j]*u[r];r=(r+63)&63;}
            const w=this.core(v*f,s,z,kA,h);const p=(this.di+j)%R;D[p]=w;D[p+R]=w;}
          y=0;const b=this.di%R+R;for(let q=0;q<=N;q++)y+=H[q]*D[b-q];
          const ay=Math.abs(y);if(ay*this.safe>s.ce)this.safe=s.ce/ay;y*=this.safe;}
        const dl=this.dly[c];dl[this.dw]=x;const dr=dl[(this.dw-this.lat+4096)&4095];
        y=(y+(dr-y)*this.byp)*this.gate;out[c][i]=y;const o=Math.abs(y);if(c?o>m.or:o>m.ol)c?m.or=o:m.ol=o;}
      this.dw=(this.dw+1)&4095;if(this.os){this.ui=(this.ui+1)&63;this.di=(this.di+this.f)%this.R;}
    }}
  takeMeters(){const r=this.m;this.m={il:0,ir:0,ol:0,or:0,clip:0,osClip:0};return r;}
}
