#version 450
layout(location=0) in vec2 vUv;
layout(location=0) out vec4 outColor;
layout(push_constant) uniform Push { float time; float aspect; } pc;

// Cena 3D raymarched (SDF) renderizada de verdade pela GPU/Vulkan:
// academia, sakuras, Yuna demonia, Ren e rivais, com luz, sombra e nevoa.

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

// retorna (distancia, material)
vec2 opU(vec2 a, vec2 b){ return a.x<b.x?a:b; }

vec2 character(vec3 p, vec3 pos, float matBody, float matHair, bool demon, bool longHair){
    p-=pos;
    vec3 dressP=vec3(p.x,p.y-0.14,p.z);
    vec2 d=vec2(sdCone(dressP,0.98,0.44),matBody);                         // vestido em cone
    d=opU(d,vec2(sdCapsule(p,vec3(-0.14,0.02,0),vec3(-0.14,0.42,0),0.085),4.0)); // pernas
    d=opU(d,vec2(sdCapsule(p,vec3( 0.14,0.02,0),vec3( 0.14,0.42,0),0.085),4.0));
    d=opU(d,vec2(sdCapsule(p,vec3(-0.24,1.02,0),vec3(-0.48,0.62,0.08),0.075),4.0)); // bracos
    d=opU(d,vec2(sdCapsule(p,vec3( 0.24,1.02,0),vec3( 0.48,0.62,0.08),0.075),4.0));
    d=opU(d,vec2(sdSphere(p-vec3(0,1.42,0),0.30),4.0));                    // rosto
    d=opU(d,vec2(sdSphere(p-vec3(0,1.56,-0.08),0.33),matHair));            // cabelo
    if(longHair){
        d=opU(d,vec2(sdCapsule(p,vec3(-0.30,1.45,-0.05),vec3(-0.34,0.75,-0.05),0.11),matHair));
        d=opU(d,vec2(sdCapsule(p,vec3( 0.30,1.45,-0.05),vec3( 0.34,0.75,-0.05),0.11),matHair));
    }
    float eyeMat=demon?9.0:10.0;
    d=opU(d,vec2(sdSphere(p-vec3(-0.11,1.44,0.27),0.045),eyeMat));         // olhos anime
    d=opU(d,vec2(sdSphere(p-vec3( 0.11,1.44,0.27),0.045),eyeMat));
    if(demon){
        vec3 hl=p-vec3(-0.20,1.72,0); hl.xy=rot(0.45)*hl.xy;
        vec3 hr=p-vec3( 0.20,1.72,0); hr.xy=rot(-0.45)*hr.xy;
        d=opU(d,vec2(sdCone(hl,0.42,0.10),7.0)); // chifre esquerdo
        d=opU(d,vec2(sdCone(hr,0.42,0.10),7.0)); // chifre direito
        vec3 wl=p-vec3(-0.55,1.05,-0.22); wl.xy=rot(0.7)*wl.xy;
        vec3 wr=p-vec3( 0.55,1.05,-0.22); wr.xy=rot(-0.7)*wr.xy;
        d=opU(d,vec2(sdBox(wl,vec3(0.55,0.28,0.035)),8.0)); // asa
        d=opU(d,vec2(sdBox(wr,vec3(0.55,0.28,0.035)),8.0)); // asa
        d=opU(d,vec2(sdCapsule(p,vec3(0.15,0.35,-0.2),vec3(0.75,0.75,-0.35),0.045),8.0)); // rabinho
        d=opU(d,vec2(sdSphere(p-vec3(0.78,0.78,-0.35),0.11),9.0)); // ponta do rabo/coracao
    }
    return d;
}

vec2 map(vec3 p){
    vec2 d=vec2(p.y, 1.0); // chao
    // Academia
    d=opU(d,vec2(sdBox(p-vec3(0,2.2,-7.5),vec3(6.4,2.2,1.1)),2.0));
    vec3 roof=p-vec3(0,4.4,-7.5); roof.x=abs(roof.x);
    d=opU(d,vec2(sdBox(roof-vec3(0,0.45,0),vec3(6.9,0.18,1.45)),3.0));
    d=opU(d,vec2(sdBox(p-vec3(0,1.05,-6.35),vec3(0.75,1.05,0.12)),6.0)); // porta
    // Sakuras
    for(int i=0;i<2;i++){
        float sx=i==0?-5.6:5.6;
        d=opU(d,vec2(sdCapsule(p,vec3(sx,0,-4.6),vec3(sx,2.5,-4.6),0.20),6.0));
        d=opU(d,vec2(sdSphere(p-vec3(sx,3.35,-4.6),1.45),5.0));
        d=opU(d,vec2(sdSphere(p-vec3(sx-0.9,2.85,-4.4),0.95),5.0));
        d=opU(d,vec2(sdSphere(p-vec3(sx+0.9,2.9,-4.8),1.0),5.0));
    }
    // Personagens anime 3D
    d=opU(d,character(p,vec3(-1.65,0,-2.4),9.0,10.0,true,true));   // Yuna demonia
    d=opU(d,character(p,vec3( 1.55,0,-2.7),11.0,12.0,false,false)); // Ren
    d=opU(d,character(p,vec3( 3.15,0,-3.4),13.0,14.0,false,true)); // rival
    d=opU(d,character(p,vec3(-3.35,0,-3.6),13.0,15.0,false,true)); // rival
    // Coracoes flutuantes
    for(int i=0;i<5;i++){
        float a=pc.time*0.7+float(i)*1.256;
        vec3 hp=vec3(-1.65+cos(a)*0.95,1.75+sin(pc.time*1.7+float(i))*0.16,-2.4+sin(a)*0.45);
        d=opU(d,vec2(sdSphere(p-hp,0.13),9.0));
    }
    return d;
}

vec3 normal(vec3 p){
    vec2 e=vec2(0.0015,0);
    return normalize(vec3(
        map(p+e.xyy).x-map(p-e.xyy).x,
        map(p+e.yxy).x-map(p-e.yxy).x,
        map(p+e.yyx).x-map(p-e.yyx).x));
}
float shadow(vec3 ro, vec3 rd){
    float res=1.0,t=0.06;
    for(int i=0;i<32;i++){
        float h=map(ro+rd*t).x;
        res=min(res,10.0*h/t);
        t+=clamp(h,0.03,0.35);
        if(h<0.001||t>18.0) break;
    }
    return clamp(res,0.0,1.0);
}
vec3 material(float m, vec3 p){
    if(m<1.5){ // chao: patio com caminho
        float path=smoothstep(1.5,1.35,abs(p.x));
        vec3 grass=mix(vec3(0.12,0.34,0.17),vec3(0.17,0.44,0.20),sin(p.x*3.0)*sin(p.z*3.0)*0.5+0.5);
        return mix(grass,vec3(0.72,0.62,0.52),path);
    }
    if(m<2.5){ // fachada com janelas acesas
        vec2 g=vec2(fract((p.x+6.4)/1.45),fract((p.y-0.4)/1.25));
        float win=step(0.22,g.x)*step(g.x,0.78)*step(0.25,g.y)*step(g.y,0.80)*step(-6.45,p.z);
        return mix(vec3(0.88,0.78,0.68),vec3(0.45,0.75,1.0),win);
    }
    if(m<3.5) return vec3(0.42,0.12,0.24);       // telhado
    if(m<4.5) return vec3(1.0,0.82,0.72);        // pele
    if(m<5.5) return vec3(1.0,0.62,0.78);        // sakura
    if(m<6.5) return vec3(0.36,0.20,0.14);       // madeira
    if(m<7.5) return vec3(0.48,0.06,0.20);       // chifres
    if(m<8.5) return vec3(0.20,0.07,0.32);       // asas/rabo
    if(m<9.5) return vec3(0.85,0.08,0.32);       // vestido Yuna/coracoes
    if(m<10.5) return vec3(0.08,0.05,0.12);      // cabelo Yuna
    if(m<11.5) return vec3(0.16,0.24,0.52);      // uniforme Ren
    if(m<12.5) return vec3(0.16,0.12,0.20);      // cabelo Ren
    if(m<13.5) return vec3(0.30,0.48,0.78);      // vestido rivais
    if(m<14.5) return vec3(0.55,0.32,0.16);      // cabelo castanho
    return vec3(0.85,0.55,0.75);                 // cabelo rosa
}

void main(){
    vec2 uv=vec2(vUv.x,1.0-vUv.y)*2.0-1.0; // Vulkan: origem do framebuffer em cima
    uv.x*=pc.aspect;
    vec3 ro=vec3(sin(pc.time*0.15)*0.7,1.85,3.6);
    vec3 ta=vec3(0,1.55,-3.2);
    vec3 fw=normalize(ta-ro);
    vec3 rt=normalize(cross(fw,vec3(0,1,0)));
    vec3 up=cross(rt,fw);
    vec3 rd=normalize(uv.x*rt+uv.y*up+1.65*fw);

    vec3 sky=mix(vec3(0.98,0.55,0.45),vec3(0.16,0.20,0.52),clamp(rd.y*1.6+0.45,0.0,1.0));
    sky+=vec3(1.0,0.65,0.35)*pow(max(dot(rd,normalize(vec3(-0.55,0.28,-0.8))),0.0),24.0);
    vec3 col=sky;

    float t=0.0; vec2 hit=vec2(0);
    for(int i=0;i<110;i++){
        vec3 p=ro+rd*t;
        hit=map(p);
        if(hit.x<0.0012||t>40.0) break;
        t+=hit.x*0.85;
    }
    if(t<40.0){
        vec3 p=ro+rd*t;
        vec3 n=normal(p);
        vec3 sunDir=normalize(vec3(-0.55,0.75,-0.35));
        float diff=max(dot(n,sunDir),0.0);
        float sh=shadow(p+n*0.02,sunDir);
        float amb=0.32+0.18*n.y;
        vec3 base=material(hit.y,p);
        vec3 lit=base*(amb+diff*sh*vec3(1.15,0.92,0.78));
        vec3 hv=normalize(sunDir-rd);
        lit+=vec3(1.0,0.85,0.7)*pow(max(dot(n,hv),0.0),42.0)*0.22*sh;
        if(hit.y>8.5&&hit.y<9.5) lit+=vec3(0.45,0.02,0.12); // brilho yandere
        float fog=1.0-exp(-t*0.028);
        col=mix(lit,sky,fog);
    }
    // Petalas caindo (pos-processamento)
    vec2 puv=vUv*vec2(18.0,10.0)+vec2(pc.time*0.35,-pc.time*0.55);
    vec2 id=floor(puv);
    float hash=fract(sin(dot(id,vec2(127.1,311.7)))*43758.5453);
    vec2 cell=fract(puv)-vec2(hash,fract(hash*7.31));
    float petal=smoothstep(0.09,0.02,length(cell*vec2(1.5,1.0)))*step(0.45,hash);
    col=mix(col,vec3(1.0,0.72,0.85),petal*0.4);
    col=pow(col,vec3(0.82));
    outColor=vec4(col,1.0);
}
