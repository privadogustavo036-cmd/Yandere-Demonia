#version 450
layout(location=0) in vec2 vUv;
layout(location=0) out vec4 outColor;
layout(push_constant) uniform Push { float time; float aspect; } pc;

// Obsessive Heart — MOBILE variant of scene.frag (native Android Vulkan).
// Same raymarched scene, reduced march/shadow/reflection steps for mobile GPUs:
// primary 140->80, soft shadow 48->24, reflection 64->32 steps.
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
float sdEllipsoid(vec3 p, vec3 r){
    float k0=length(p/r); float k1=length(p/(r*r));
    return k0*(k0-1.0)/max(k1,0.0001);
}
float smin(float a,float b,float k){
    float h=clamp(0.5+0.5*(b-a)/k,0.0,1.0);
    return mix(b,a,h)-k*h*(1.0-h);
}
vec2 opS(vec2 a, vec2 b, float k){
    float d=smin(a.x,b.x,k);
    return vec2(d, a.x<b.x?a.y:b.y);
}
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
    bool male=!longHair;
    vec2 d=vec2(1e5,matBody);
    // Pernas longas + meias + sapatos (adeus, bloco Minecraft)
    d=opS(d,vec2(sdCapsule(p,vec3(-0.15,0.10,0),vec3(-0.16,0.62,0),0.085),male?11.0:4.0),0.05);
    d=opS(d,vec2(sdCapsule(p,vec3( 0.15,0.10,0),vec3( 0.16,0.62,0),0.085),male?11.0:4.0),0.05);
    if(!male){
        d=opU(d,vec2(sdCapsule(p,vec3(-0.15,0.10,0),vec3(-0.15,0.34,0),0.092),19.0)); // meias
        d=opU(d,vec2(sdCapsule(p,vec3( 0.15,0.10,0),vec3( 0.15,0.34,0),0.092),19.0));
    }
    d=opU(d,vec2(sdEllipsoid(p-vec3(-0.15,0.055,0.08),vec3(0.10,0.055,0.19)),10.0));
    d=opU(d,vec2(sdEllipsoid(p-vec3( 0.15,0.055,0.08),vec3(0.10,0.055,0.19)),10.0));
    if(male){
        // Ren: calca + camisa + jaqueta
        d=opS(d,vec2(sdEllipsoid(p-vec3(0,1.02,0),vec3(0.34,0.46,0.24)),19.0),0.08);
        d=opU(d,vec2(sdEllipsoid(p-vec3(-0.27,1.04,-0.03),vec3(0.16,0.44,0.25)),11.0));
        d=opU(d,vec2(sdEllipsoid(p-vec3( 0.27,1.04,-0.03),vec3(0.16,0.44,0.25)),11.0));
    } else {
        // Saia em camadas com babado + torso afunilado
        vec3 skirtP=vec3(p.x,p.y-0.52,p.z);
        d=opS(d,vec2(sdCone(skirtP,0.52,0.47),matBody),0.06);
        for(int i=0;i<10;i++){
            float a=float(i)*0.6283;
            vec3 fp=vec3(cos(a)*0.43,0.54,sin(a)*0.43);
            d=opU(d,vec2(sdSphere(p-fp,0.085),19.0)); // babado branco
        }
        d=opS(d,vec2(sdEllipsoid(p-vec3(0,1.16,0),vec3(0.27,0.36,0.21)),matBody),0.09);
        d=opU(d,vec2(sdEllipsoid(p-vec3(0,1.42,0.05),vec3(0.24,0.13,0.20)),19.0)); // gola
        d=opU(d,vec2(sdSphere(p-vec3(0,1.34,0.24),0.085),9.0));                     // laco
        d=opU(d,vec2(sdEllipsoid(p-vec3(-0.13,1.36,0.22),vec3(0.11,0.06,0.05)),9.0));
        d=opU(d,vec2(sdEllipsoid(p-vec3( 0.13,1.36,0.22),vec3(0.11,0.06,0.05)),9.0));
    }
    // Bracos dobrados com mangas e maos
    d=opS(d,vec2(sdCapsule(p,vec3(-0.28,1.34,0),vec3(-0.46,1.02,0.06),0.095),matBody),0.05);
    d=opS(d,vec2(sdCapsule(p,vec3( 0.28,1.34,0),vec3( 0.46,1.02,0.06),0.095),matBody),0.05);
    d=opS(d,vec2(sdCapsule(p,vec3(-0.46,1.02,0.06),vec3(-0.38,0.74,0.16),0.07),4.0),0.04);
    d=opS(d,vec2(sdCapsule(p,vec3( 0.46,1.02,0.06),vec3( 0.38,0.74,0.16),0.07),4.0),0.04);
    d=opU(d,vec2(sdSphere(p-vec3(-0.38,0.71,0.17),0.075),4.0));
    d=opU(d,vec2(sdSphere(p-vec3( 0.38,0.71,0.17),0.075),4.0));
    // Pescoco + cabeca anime (elipsoide + queixo)
    d=opS(d,vec2(sdCapsule(p,vec3(0,1.42,0),vec3(0,1.62,0),0.09),4.0),0.05);
    d=opS(d,vec2(sdEllipsoid(p-vec3(0,1.86,0),vec3(0.33,0.39,0.31)),4.0),0.06);
    d=opS(d,vec2(sdEllipsoid(p-vec3(0,1.62,0.10),vec3(0.20,0.20,0.20)),4.0),0.08);
    // Cabelo: volume atras + franja + mechas laterais
    d=opS(d,vec2(sdEllipsoid(p-vec3(0,1.98,-0.10),vec3(0.37,0.42,0.34)),matHair),0.07);
    for(int i=-2;i<=2;i++){
        vec3 fp=vec3(float(i)*0.13,2.08-abs(float(i))*0.035,0.24);
        d=opU(d,vec2(sdEllipsoid(p-fp,vec3(0.105,0.17,0.10)),matHair)); // franja em mechas
    }
    if(longHair){
        for(int side=-1;side<=1;side+=2){
            float sx=float(side);
            d=opS(d,vec2(sdCapsule(p,vec3(sx*0.33,1.95,-0.02),vec3(sx*0.40,1.15,-0.06),0.115),matHair),0.06);
            d=opS(d,vec2(sdCapsule(p,vec3(sx*0.40,1.15,-0.06),vec3(sx*0.36,0.72,-0.02),0.085),matHair),0.05);
            d=opU(d,vec2(sdSphere(p-vec3(sx*0.36,0.68,-0.02),0.09),demon?20.0:matHair)); // pontas
            d=opU(d,vec2(sdCapsule(p,vec3(sx*0.27,1.86,0.20),vec3(sx*0.31,1.42,0.22),0.065),matHair)); // mecha do rosto
        }
    } else {
        for(int i=-2;i<=2;i++){ // espetos do Ren
            vec3 sp=p-vec3(float(i)*0.13,2.24,-0.02); sp.xy=rot(float(i)*-0.22)*sp.xy;
            d=opU(d,vec2(sdCone(sp,0.24,0.085),matHair));
        }
    }
    // Rosto anime detalhado
    float irisMat=demon?9.0:11.0;
    d=opU(d,vec2(sdEllipsoid(p-vec3(-0.125,1.88,0.285),vec3(0.055,0.095,0.035)),10.0)); // olhos grandes
    d=opU(d,vec2(sdEllipsoid(p-vec3( 0.125,1.88,0.285),vec3(0.055,0.095,0.035)),10.0));
    d=opU(d,vec2(sdEllipsoid(p-vec3(-0.125,1.875,0.305),vec3(0.038,0.070,0.025)),irisMat));
    d=opU(d,vec2(sdEllipsoid(p-vec3( 0.125,1.875,0.305),vec3(0.038,0.070,0.025)),irisMat));
    d=opU(d,vec2(sdSphere(p-vec3(-0.11,1.92,0.325),0.018),17.0));
    d=opU(d,vec2(sdSphere(p-vec3( 0.14,1.92,0.325),0.018),17.0));
    d=opU(d,vec2(sdCapsule(p,vec3(-0.185,1.98,0.27),vec3(-0.07,2.01,0.28),0.014),10.0)); // cilios/sobrancelhas
    d=opU(d,vec2(sdCapsule(p,vec3( 0.07,2.01,0.28),vec3( 0.185,1.98,0.27),0.014),10.0));
    d=opU(d,vec2(sdSphere(p-vec3(0,1.78,0.315),0.022),18.0));                            // nariz
    d=opU(d,vec2(sdEllipsoid(p-vec3(-0.20,1.76,0.24),vec3(0.075,0.045,0.04)),18.0));     // blush
    d=opU(d,vec2(sdEllipsoid(p-vec3( 0.20,1.76,0.24),vec3(0.075,0.045,0.04)),18.0));
    d=opU(d,vec2(sdEllipsoid(p-vec3(0,1.68,0.30),vec3(0.045,0.022,0.025)),9.0));         // boca
    if(demon){
        // Chifres curvos segmentados
        for(int side=-1;side<=1;side+=2){
            float sx=float(side);
            d=opS(d,vec2(sdCapsule(p,vec3(sx*0.20,2.18,0),vec3(sx*0.34,2.42,-0.04),0.075),7.0),0.04);
            d=opS(d,vec2(sdCapsule(p,vec3(sx*0.34,2.42,-0.04),vec3(sx*0.42,2.66,-0.10),0.05),7.0),0.04);
            d=opU(d,vec2(sdSphere(p-vec3(sx*0.43,2.70,-0.11),0.035),9.0));
        }
        // Asas de morcego em camadas com ossos
        for(int side=-1;side<=1;side+=2){
            float sx=float(side);
            for(int i=0;i<3;i++){
                vec3 wp=p-vec3(sx*(0.62+float(i)*0.16),1.52-float(i)*0.20,-0.30);
                wp.xy=rot(sx*(0.55-float(i)*0.28))*wp.xy;
                d=opU(d,vec2(sdEllipsoid(wp,vec3(0.52,0.20,0.035)),8.0));
            }
            d=opU(d,vec2(sdCapsule(p,vec3(sx*0.18,1.42,-0.24),vec3(sx*0.95,1.95,-0.34),0.045),7.0));
            d=opU(d,vec2(sdCapsule(p,vec3(sx*0.95,1.95,-0.34),vec3(sx*1.18,1.45,-0.34),0.035),7.0));
        }
        // Rabinho curvo com coracao na ponta
        d=opS(d,vec2(sdCapsule(p,vec3(0.16,0.72,-0.20),vec3(0.62,0.62,-0.38),0.042),8.0),0.04);
        d=opS(d,vec2(sdCapsule(p,vec3(0.62,0.62,-0.38),vec3(0.86,1.02,-0.36),0.038),8.0),0.04);
        d=opU(d,vec2(sdSphere(p-vec3(0.80,1.10,-0.36),0.085),9.0));
        d=opU(d,vec2(sdSphere(p-vec3(0.93,1.10,-0.36),0.085),9.0));
        vec3 hp=vec3(p.x-0.865,p.y-1.13,p.z+0.36); hp.y=-hp.y;
        d=opU(d,vec2(sdCone(hp,0.17,0.11),9.0));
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
    for(int i=0;i<24;i++){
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
    if(m<18.5){ rough=0.8; return vec3(1.0,0.55,0.62); }      // blush
    if(m<19.5){ rough=0.65; return vec3(0.96,0.94,0.98); }    // branco (meias/gola/babado)
    rough=0.5; emissive=vec3(0.20,0.02,0.08); return vec3(0.95,0.35,0.62); // pontas rosa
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
    for(int i=0;i<32;i++){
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
    vec3 ro=vec3(sin(pc.time*0.15)*0.6,1.72,2.55);
    vec3 ta=vec3(0,1.42,-3.2);
    vec3 fw=normalize(ta-ro);
    vec3 rt=normalize(cross(fw,vec3(0,1,0)));
    vec3 up=cross(rt,fw);
    vec3 rd=normalize(uv.x*rt+uv.y*up+1.65*fw);
    vec3 sky=skyColor(rd);
    vec3 col=sky;
    float bloom=pow(max(dot(rd,normalize(vec3(-0.55,0.30,-0.8))),0.0),10.0)*0.16;

    float t=0.0; vec2 hit=vec2(0);
    for(int i=0;i<80;i++){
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
