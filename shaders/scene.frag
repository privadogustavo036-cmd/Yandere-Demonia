#version 450
layout(location=0) in vec2 vUv;
layout(location=0) out vec4 outColor;
layout(push_constant) uniform Push { float time; float aspect; } pc;

// YANDERE DEMONIA — renderizador Vulkan "Ultra"
// Ray marching SDF + ray-traced soft shadows + reflexos ray-traced no patio molhado
// + ambient occlusion + GI aproximado (hemisferio + bounce rosa das sakuras)
// + materiais PBR-ish (Fresnel/especular) + bloom + ACES + vinheta + grao de filme.
// Renderizado com supersampling (2x) e reduzido para o frame final.

float sdBox(vec3 p, vec3 b){ vec3 q=abs(p)-b; return length(max(q,0.0))+min(max(q.x,max(q.y,q.z)),0.0); }
float sdSphere(vec3 p,float r){ return length(p)-r; }
float sdCapsule(vec3 p,vec3 a,vec3 b,float r){
    vec3 pa=p-a, ba=b-a;
    float h=clamp(dot(pa,ba)/dot(ba,ba),0.0,1.0);
    return length(pa-ba*h)-r;
}
float sdCone(vec3 p,float h,float r){
    float radial=length(p.xz)-r*(1.0-p.y/h);
    return max(radial,max(-p.y,p.y-h))*0.8;
}
mat2 rot(float a){ float c=cos(a),s=sin(a); return mat2(c,-s,s,c); }
vec2 opU(vec2 a, vec2 b){ return a.x<b.x?a:b; }
float hash(vec2 p){ return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453); }
float noise(vec2 p){
    vec2 i=floor(p),f=fract(p); f=f*f*(3.0-2.0*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),
               mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),f.x),f.y);
}
float fbm(vec2 p){ return noise(p)*0.55+noise(p*2.13)*0.28+noise(p*4.41)*0.17; }

vec2 character(vec3 p, vec3 pos, float matBody, float matHair, bool demon, bool longHair){
    p-=pos;
    vec3 dressP=vec3(p.x,p.y-0.14,p.z);
    vec2 d=vec2(sdCone(dressP,0.98,0.44),matBody);
    d=opU(d,vec2(sdCapsule(p,vec3(-0.14,0.02,0),vec3(-0.14,0.42,0),0.085),4.0));
    d=opU(d,vec2(sdCapsule(p,vec3( 0.14,0.02,0),vec3( 0.14,0.42,0),0.085),4.0));
    d=opU(d,vec2(sdBox(p-vec3(-0.14,0.035,0.07),vec3(0.09,0.035,0.15)),10.0)); // sapatos
    d=opU(d,vec2(sdBox(p-vec3( 0.14,0.035,0.07),vec3(0.09,0.035,0.15)),10.0));
    d=opU(d,vec2(sdCapsule(p,vec3(-0.24,1.02,0),vec3(-0.48,0.62,0.08),0.075),4.0));
    d=opU(d,vec2(sdCapsule(p,vec3( 0.24,1.02,0),vec3( 0.48,0.62,0.08),0.075),4.0));
    d=opU(d,vec2(sdSphere(p-vec3(0,1.42,0),0.30),4.0));
    d=opU(d,vec2(sdSphere(p-vec3(0,1.56,-0.08),0.33),matHair));
        if(longHair){
        d=opU(d,vec2(sdCapsule(p,vec3(-0.30,1.45,-0.05),vec3(-0.34,0.75,-0.05),0.11),matHair));
        d=opU(d,vec2(sdCapsule(p,vec3( 0.30,1.45,-0.05),vec3( 0.34,0.75,-0.05),0.11),matHair));
    }
    float eyeMat=demon?9.0:10.0;
    d=opU(d,vec2(sdSphere(p-vec3(-0.11,1.44,0.27),0.048),eyeMat));
    d=opU(d,vec2(sdSphere(p-vec3( 0.11,1.44,0.27),0.048),eyeMat));
    d=opU(d,vec2(sdSphere(p-vec3(-0.095,1.465,0.305),0.016),17.0)); // brilho nos olhos
    d=opU(d,vec2(sdSphere(p-vec3( 0.125,1.465,0.305),0.016),17.0));
    d=opU(d,vec2(sdSphere(p-vec3(-0.19,1.34,0.24),0.055),18.0));    // blush
    d=opU(d,vec2(sdSphere(p-vec3( 0.19,1.34,0.24),0.055),18.0));
    d=opU(d,vec2(sdSphere(p-vec3(0,1.31,0.29),0.028),9.0));         // boca
    d=opU(d,vec2(sdSphere(p-vec3(0,1.08,0.24),0.085),9.0));         // laco/coracao no peito
    if(demon){
        vec3 hl=p-vec3(-0.20,1.72,0); hl.xy=rot(0.45)*hl.xy;
        vec3 hr=p-vec3( 0.20,1.72,0); hr.xy=rot(-0.45)*hr.xy;
        d=opU(d,vec2(sdCone(hl,0.42,0.10),7.0));
        d=opU(d,vec2(sdCone(hr,0.42,0.10),7.0));
        vec3 wl=p-vec3(-0.55,1.05,-0.22); wl.xy=rot(0.7)*wl.xy;
        vec3 wr=p-vec3( 0.55,1.05,-0.22); wr.xy=rot(-0.7)*wr.xy;
        d=opU(d,vec2(sdBox(wl,vec3(0.55,0.28,0.035)),8.0));
        d=opU(d,vec2(sdBox(wr,vec3(0.55,0.28,0.035)),8.0));
        d=opU(d,vec2(sdCapsule(p,vec3(0.15,0.35,-0.2),vec3(0.75,0.75,-0.35),0.045),8.0));
        d=opU(d,vec2(sdSphere(p-vec3(0.78,0.78,-0.35),0.11),9.0));
    }
    return d;
}

vec2 map(vec3 p){
    vec2 d=vec2(p.y,1.0);
    d=opU(d,vec2(sdBox(p-vec3(0,2.2,-7.5),vec3(6.4,2.2,1.1)),2.0));
    vec3 roof=p-vec3(0,4.4,-7.5); roof.x=abs(roof.x);
    d=opU(d,vec2(sdBox(roof-vec3(0,0.45,0),vec3(6.9,0.18,1.45)),3.0));
    d=opU(d,vec2(sdBox(p-vec3(0,1.05,-6.35),vec3(0.75,1.05,0.12)),6.0));
    d=opU(d,vec2(sdBox(p-vec3(0,3.95,-6.32),vec3(1.7,0.30,0.08)),8.0)); // placa da academia
    for(int i=-2;i<=2;i++)
        d=opU(d,vec2(sdCapsule(p,vec3(float(i)*2.6,0,-6.25),vec3(float(i)*2.6,3.6,-6.25),0.13),2.0)); // colunas
    for(int i=0;i<2;i++){
        float sx=i==0?-5.6:5.6;
        d=opU(d,vec2(sdCapsule(p,vec3(sx,0,-4.6),vec3(sx,2.5,-4.6),0.20),6.0));
        float sway=sin(pc.time*0.8+sx)*0.03;
        float blob=fbm(p.xy*2.4+sx)*0.22;
        d=opU(d,vec2(sdSphere(p-vec3(sx+sway,3.35,-4.6),1.45)-blob,5.0));
        d=opU(d,vec2(sdSphere(p-vec3(sx-0.9+sway,2.85,-4.4),0.95)-blob*0.7,5.0));
        d=opU(d,vec2(sdSphere(p-vec3(sx+0.9+sway,2.9,-4.8),1.0)-blob*0.7,5.0));
    }
    d=opU(d,character(p,vec3(-1.65,0,-2.4),9.0,10.0,true,true));
    d=opU(d,character(p,vec3( 1.55,0,-2.7),11.0,12.0,false,false));
    d=opU(d,character(p,vec3( 3.15,0,-3.4),13.0,14.0,false,true));
    d=opU(d,character(p,vec3(-3.35,0,-3.6),13.0,15.0,false,true));
    for(int i=0;i<7;i++){
        float a=pc.time*0.7+float(i)*0.897;
        vec3 hp=vec3(-1.65+cos(a)*0.95,1.75+sin(pc.time*1.7+float(i))*0.16,-2.4+sin(a)*0.45);
        d=opU(d,vec2(sdSphere(p-hp,0.13),9.0));
    }
    return d;
}

vec3 calcNormal(vec3 p){
    vec2 e=vec2(0.0015,0);
    return normalize(vec3(
        map(p+e.xyy).x-map(p-e.xyy).x,
        map(p+e.yxy).x-map(p-e.yxy).x,
        map(p+e.yyx).x-map(p-e.yyx).x));
}
float softShadow(vec3 ro, vec3 rd){ // ray-traced soft shadow
    float res=1.0,t=0.05;
    for(int i=0;i<48;i++){
        float h=map(ro+rd*t).x;
        res=min(res,14.0*h/t);
        t+=clamp(h,0.025,0.30);
        if(h<0.001||t>20.0) break;
    }
    return clamp(res,0.0,1.0);
}
float ambientOcclusion(vec3 p, vec3 n){
    float occ=0.0,sca=1.0;
    for(int i=0;i<5;i++){
        float h=0.02+0.11*float(i);
        float d=map(p+n*h).x;
        occ+=(h-d)*sca;
        sca*=0.72;
    }
    return clamp(1.0-1.6*occ,0.0,1.0);
}
vec3 skyColor(vec3 rd){
    vec3 sky=mix(vec3(1.05,0.52,0.38),vec3(0.10,0.16,0.48),clamp(rd.y*1.7+0.42,0.0,1.0));
    vec3 sunDir=normalize(vec3(-0.55,0.30,-0.8));
    float s=max(dot(rd,sunDir),0.0);
    sky+=vec3(1.2,0.62,0.30)*pow(s,18.0);          // halo
    sky+=vec3(1.6,1.05,0.65)*pow(s,350.0);         // disco solar
    if(rd.y>0.02){                                  // nuvens FBM
        vec2 cuv=rd.xz/(rd.y+0.18)*1.4+vec2(pc.time*0.012,0);
        float cl=smoothstep(0.52,0.78,fbm(cuv))*smoothstep(0.0,0.25,rd.y);
        sky=mix(sky,vec3(1.05,0.72,0.72),cl*0.55);
    }
    return sky;
}
vec3 material(float m, vec3 p, out float rough, out vec3 emissive){
    rough=0.75; emissive=vec3(0);
    if(m<1.5){
        float path=smoothstep(1.55,1.35,abs(p.x));
        float detail=fbm(p.xz*6.0);
        vec3 grass=mix(vec3(0.07,0.26,0.11),vec3(0.20,0.52,0.20),detail);
        vec3 stone=mix(vec3(0.55,0.47,0.42),vec3(0.78,0.68,0.58),fbm(p.xz*3.0));
        float joints=smoothstep(0.03,0.0,abs(fract(p.z*0.8)-0.5)-0.47);
        stone*=1.0-joints*0.25;
        rough=mix(0.95,0.22,path); // patio molhado = reflexo ray-traced
        return mix(grass,stone,path);
    }
    if(m<2.5){
        vec2 g=vec2(fract((p.x+6.4)/1.45),fract((p.y-0.4)/1.25));
        float win=step(0.22,g.x)*step(g.x,0.78)*step(0.25,g.y)*step(g.y,0.80)*step(-6.45,p.z);
        float lit=step(0.45,hash(floor(vec2((p.x+6.4)/1.45,(p.y-0.4)/1.25))));
        vec3 wall=mix(vec3(0.82,0.70,0.60),vec3(0.92,0.82,0.72),fbm(p.xy*4.0));
        vec3 glass=mix(vec3(0.20,0.38,0.62),vec3(1.15,0.78,0.42),lit);
        emissive=vec3(1.0,0.62,0.28)*win*lit*0.85;
        rough=mix(0.85,0.12,win);
        return mix(wall,glass,win);
    }
    if(m<3.5){ rough=0.6; return mix(vec3(0.34,0.09,0.19),vec3(0.52,0.16,0.28),step(0.5,fract(p.x*3.2))); }
    if(m<4.5){ rough=0.55; return vec3(1.0,0.80,0.70); }
    if(m<5.5){ rough=0.9; return mix(vec3(0.95,0.48,0.66),vec3(1.05,0.72,0.84),fbm(p.xy*5.0+p.z)); }
    if(m<6.5){ rough=0.9; return mix(vec3(0.28,0.16,0.11),vec3(0.45,0.28,0.18),fbm(p.xy*7.0)); }
    if(m<7.5){ rough=0.35; return vec3(0.52,0.05,0.20); }
    if(m<8.5){ rough=0.45; return vec3(0.17,0.05,0.30); }
    if(m<9.5){ rough=0.4; emissive=vec3(0.55,0.03,0.14); return vec3(0.88,0.07,0.32); }
    if(m<10.5){ rough=0.5; return vec3(0.07,0.045,0.11); }
    if(m<11.5){ rough=0.7; return vec3(0.14,0.22,0.52); }
    if(m<12.5){ rough=0.55; return vec3(0.15,0.11,0.19); }
    if(m<13.5){ rough=0.7; return vec3(0.28,0.46,0.80); }
    if(m<14.5){ rough=0.55; return vec3(0.55,0.32,0.16); }
    if(m<15.5){ rough=0.55; return vec3(0.86,0.54,0.76); }
    if(m<16.5){ rough=0.25; return vec3(0.55,0.48,0.72); }  // brilho cabelo
    if(m<17.5){ rough=0.3; emissive=vec3(0.25); return vec3(0.95); }
    rough=0.8; return vec3(1.0,0.55,0.62);                    // blush
}

vec3 shade(vec3 p, vec3 n, float mat, vec3 rd, bool primary){
    float rough; vec3 emissive;
    vec3 base=material(mat,p,rough,emissive);
    vec3 sunDir=normalize(vec3(-0.55,0.75,-0.35));
    float diff=max(dot(n,sunDir),0.0);
    float sh=primary?softShadow(p+n*0.02,sunDir):1.0;
    float ao=primary?ambientOcclusion(p,n):1.0;
    // GI aproximado: ceu/chao + bounce rosa das sakuras
    vec3 hemi=mix(vec3(0.22,0.16,0.14),vec3(0.38,0.42,0.62),n.y*0.5+0.5);
    float sakuraBounce=exp(-abs(abs(p.x)-5.6)*0.55)*0.20;
    vec3 ambient=(hemi+vec3(0.85,0.35,0.5)*sakuraBounce)*ao;
    vec3 col=base*(ambient+diff*sh*vec3(1.35,1.02,0.80));
    // Especular PBR-ish (GGX simplificado) + Fresnel
    vec3 hv=normalize(sunDir-rd);
    float specPow=mix(220.0,10.0,rough);
    float fres=pow(1.0-max(dot(n,-rd),0.0),5.0);
    col+=vec3(1.2,0.95,0.78)*pow(max(dot(n,hv),0.0),specPow)*(0.10+0.55*fres)*sh;
    col+=skyColor(reflect(rd,n))*fres*mix(0.35,0.04,rough);
    col+=emissive;
    return col;
}

vec3 traceReflection(vec3 ro, vec3 rd){ // reflexo ray-traced (1 bounce)
    float t=0.05; vec2 hit=vec2(0);
    for(int i=0;i<64;i++){
        hit=map(ro+rd*t);
        if(hit.x<0.002||t>30.0) break;
        t+=hit.x*0.85;
    }
    if(t>=30.0) return skyColor(rd);
    vec3 p=ro+rd*t;
    return shade(p,calcNormal(p),hit.y,rd,false);
}

vec3 aces(vec3 x){
    return clamp((x*(2.51*x+0.03))/(x*(2.43*x+0.59)+0.14),0.0,1.0);
}

void main(){
    vec2 uv=vec2(vUv.x,1.0-vUv.y)*2.0-1.0;
    uv.x*=pc.aspect;
    vec3 ro=vec3(sin(pc.time*0.15)*0.7,1.85,3.6);
    vec3 ta=vec3(0,1.55,-3.2);
    vec3 fw=normalize(ta-ro);
    vec3 rt=normalize(cross(fw,vec3(0,1,0)));
    vec3 up=cross(rt,fw);
    vec3 rd=normalize(uv.x*rt+uv.y*up+1.65*fw);
    vec3 sky=skyColor(rd);
    vec3 col=sky;
    float bloom=pow(max(dot(rd,normalize(vec3(-0.55,0.30,-0.8))),0.0),10.0)*0.16;

    float t=0.0; vec2 hit=vec2(0);
    for(int i=0;i<140;i++){
        hit=map(ro+rd*t);
        if(hit.x<0.0011||t>42.0) break;
        t+=hit.x*0.82;
    }
    if(t<42.0){
        vec3 p=ro+rd*t;
        vec3 n=calcNormal(p);
        // micro-detalhe de normal (grama/pedra/folhagem)
        if(hit.y<2.5||(hit.y>4.5&&hit.y<5.5)){
            float e=fbm(p.xz*14.0+p.y*3.0)-0.5;
            n=normalize(n+vec3(e,0.0,e*0.7)*0.35);
        }
        col=shade(p,n,hit.y,rd,true);
        // Reflexo ray-traced no patio molhado e vidros
        float rough; vec3 em; material(hit.y,p,rough,em);
        if(rough<0.30){
            vec3 rdir=reflect(rd,n);
            vec3 refl=traceReflection(p+n*0.03,rdir);
            float fres=pow(1.0-max(dot(n,-rd),0.0),3.0);
            col=mix(col,refl,clamp(0.18+0.62*fres,0.0,0.78));
        }
        if(hit.y>8.5&&hit.y<9.5) bloom+=0.30;       // bloom dos coracoes
        if(hit.y>1.5&&hit.y<2.5) bloom+=length(em)*0.18;
        float fog=1.0-exp(-t*0.020);
        col=mix(col,sky,fog);
    }
    // God rays / bloom do sol
    col+=vec3(1.1,0.62,0.38)*bloom;
    // Petalas
    vec2 puv=vUv*vec2(18.0,10.0)+vec2(pc.time*0.35,-pc.time*0.55);
    vec2 id=floor(puv);
    float h=hash(id);
    vec2 cell=fract(puv)-vec2(h,fract(h*7.31));
    float petal=smoothstep(0.09,0.02,length(cell*vec2(1.5,1.0)))*step(0.45,h);
    col=mix(col,vec3(1.05,0.70,0.84),petal*0.45);
    // Pos: ACES + gamma + vinheta + grao
    col=aces(col*1.02);
    col=pow(col,vec3(0.82));
    float vig=1.0-0.32*dot(uv*vec2(0.62,0.85),uv*vec2(0.62,0.85));
    col*=clamp(vig,0.55,1.0);
    col+=(hash(vUv*vec2(1920,1080)+fract(pc.time))-0.5)*0.018;
    outColor=vec4(clamp(col,0.0,1.0),1.0);
}
