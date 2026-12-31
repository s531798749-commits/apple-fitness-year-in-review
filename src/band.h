#include <simd/simd.h>
#include <algorithm>
#include <cmath>
using F3=simd_float3;
static inline float clamp01(float x){return std::min(1.f,std::max(0.f,x));}
static inline float smooth01(float x){x=clamp01(x);return x*x*(3-2*x);}
static inline float quart(float x){return x*x*x*x;}
static inline float oct(float x){return quart(x*x);}
static inline float angleOf(float x,float y){
    float ax=fabsf(x),ay=fabsf(y);
    float v=min(ax,ay)/max(.00001f,max(ax,ay));
    float q=v*v;
    float a=v*(.9997878f+q*(-.3258084f+q*(.15557865f+q*(-.0443266f))));
    if(ay>ax)a=1.57079633f-a;
    if(x<0)a=3.14159265f-a;
    return y<0?-a:a;
}
static void pointerMark(int type,double x,double y,double a,double size,double op,double ratio){
    push();move(x,y);CGContextScaleCTM(g,1,ratio);rot(a);scale(size);
    if(type==2)rot(-pi*.5);
    const auto c=0x08070a;
    double h=type==1?-.095:0;
    line(-.293,0,.247+h,0,.092,c,op);
    line(.079+h,-.182,.271+h,0,.092,c,op);
    line(.079+h,.182,.271+h,0,.092,c,op);
    if(type==1){line(.172,-.181,.36,0,.092,c,op);line(.172,.181,.36,0,.092,c,op);}
    pop();
}
// Layer drawing uses analytic coverage at both edges, including the orbiting end cap.
static void ring(int id,float cx,float cy,float R,float w,float ratio,float roll,float end,float ext,float alpha,float phase,float arrow=1){
    if(alpha<=.001f || w<.8)return;
    int W=CGBitmapContextGetWidth(g),H=CGBitmapContextGetHeight(g),S=CGBitmapContextGetBytesPerRow(g)/4;
    uint32_t* dst=(uint32_t*)CGBitmapContextGetData(g);
    float scale=W/1080.f,inv=1/scale;
    float cs=cosf(roll),sn=sinf(roll),ce=cosf(end),se=sinf(end);
    float half=.5f*w,Ro=R+half+2;
    float span=Ro*sqrtf(ratio*ratio*cs*cs+sn*sn)+ext*ratio+2;
    int first=max(0,(int)((cy-span)*scale)),last=min(H,(int)((cy+span)*scale)+1);
    if(last<=first)return;
    const F3 lows[]={{209,0,32},{63,199,0},{0,139,221}};
    const F3 highs[]={{255,36,121},{193,255,6},{0,254,239}};
    F3 low=lows[id],high=highs[id];
    float tx=R*se,ty=-R*ce-ext;
    float sunx=cosf(phase),suny=sinf(phase);
    float capR=half;
    int start=max(0,int((cx-Ro-ext*fabs(sn))*scale)),stop=min(W,int((cx+Ro+ext*fabs(sn))*scale)+1);
    float hwInv=1/half;
    int block=48;
    dispatch_apply((last-first+block-1)/block,dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^(size_t batch){
      for(int j=first+batch*block;j<min(last,first+int(batch+1)*block);j++){
        float dy=(j+.5f)*inv-cy;
        auto out=dst+j*S;
        for(int i=start;i<stop;i++){
            float dx=(i+.5f)*inv-cx;
            float x=dx*cs+dy*sn,y=(dy*cs-dx*sn)/ratio;
            float v0=y-min(ext,max(-ext,y));
            float rr=x*x+v0*v0;
            if(rr>Ro*Ro+10||rr<(R-half-2)*(R-half-2))continue;
            float dist=sqrtf(rr);
            float d=dist-R,t=d*hwInv;
            float nx=x/dist,ny=v0/dist;
            float across=x*ce+v0*se, along=x*se-v0*ce;
            float a=angleOf(along,across)*.15915494309f;
            float capDist=hypotf(x-tx,y-ty);
            float capAlpha=across<0?0:clamp01(.5f+(capR-capDist)*scale);
            bool cap=capAlpha>0;
            bool lip=cap||a<0;
            float grad=a+(a<0?1.f:0.f);
            if(cap)grad=1;
            float blend=smooth01(.02f+grad*.98f);
            F3 base=low+(high-low)*blend;
            float facing=nx*sunx+ny*suny;
            float d2=clamp01(t*t),edge=d2*d2*d2;
            float normal=-(nx*.42f+ny*.84f)*t;
            if(cap){
                float ca=clamp01(capDist/half);
                edge=quart(ca)*ca*ca;
                normal=-((x-tx)*.42f+(y-ty)*.84f)*hwInv;
            }
            float gloss=oct(.5f+.5f*facing);
            float dim=.94f+.051f*facing+.085f*normal-.19f*edge;
            float white=.047f*gloss+.058f*quart(clamp01(normal+.32f))+.17f*quart(edge)*clamp01(.54f+normal);
            if(!lip&&along>0){
                float z=clamp01((capDist-half)/(1.82f*half));
                float shade=1-.65f*quart(1-z);
                dim*=shade;white*=shade;
            }
            float edgePx=(half-fabsf(d))*scale/sqrtf(1+ny*ny*(1/(ratio*ratio)-1));
            float coverage=clamp01(.5f+edgePx)*alpha;
            F3 rgb=base*dim+F3{255,255,255}*white;
            if(cap && capAlpha<1.f){
                // Resolve the rounded head against the shaded tail at device resolution.
                F3 tail=low*(.35f*(.94f+.051f*facing-.19f*edge));
                rgb=tail+(rgb-tail)*capAlpha;
            }
            if(coverage<1){
                unsigned old=out[i];
                F3 bg={(float)((old>>16)&255),(float)((old>>8)&255),(float)(old&255)};
                rgb=bg+(rgb-bg)*coverage;
            }
            auto px=__builtin_convertvector(simd_clamp(rgb+.5f,0.f,255.f),simd_uint3);
            out[i]=0xff000000|px.x<<16|px.y<<8|px.z;
        }
      }
    });
    if(arrow>.005f){
        push();move(cx,cy);rot(roll);
        pointerMark(id,tx,ty*ratio,end,w,alpha*arrow,ratio);pop();
    }
}
