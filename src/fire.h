static float seed01(unsigned x){
    x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; x^=x>>16;
    return (x&0xffff)/65535.f;
}
static float noise(float x,float y){
    static const auto table=[](){array<float,256*256> a;for(int i=0;i<65536;i++)a[i]=2*seed01(i+1)-1;return a;}();
    int i=(int)floorf(x),j=(int)floorf(y);
    float u=smooth01(x-i),v=smooth01(y-j);
    int col=i&255,next=(i+1)&255,r=(j&255)*256,rr=((j+1)&255)*256;
    float a=table[r+col]+u*(table[r+next]-table[r+col]),b=table[rr+col]+u*(table[rr+next]-table[rr+col]);
    return a+(b-a)*v;
}
static float heat(double f){return cut(f,509,549)*(1-cut(f,691,725));}
static void fire(double frame,double cx,double cy,double radius,double width,double now){
    float amp=heat(frame);
    if(amp<.001)return;
    float t=(now-635)/60.f;
    float pulse=1.045+.052*sin(t*4.2)+.034*sin(t*6.8);
    int W=CGBitmapContextGetWidth(g),H=CGBitmapContextGetHeight(g),stride=CGBitmapContextGetBytesPerRow(g)/4;
    auto dst=(uint32_t*)CGBitmapContextGetData(g);
    float res=W/1080.f,inv=1/res;
    float R=radius,half=width*.5f;
    int ymin=(int)((cy-radius-half-208)*res),ymax=(int)((cy+radius+half+94)*res);
    dispatch_apply((ymax-ymin+31)/32,dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^(size_t block){
        for(int j=ymin+block*32;j<min(ymax,ymin+32*int(block+1));j++){
            uint32_t* out=dst+j*stride;
            float y=(j+.5f)*inv-cy;
            for(int i=0;i<W;i++){
                float x=(i+.5f)*inv-cx;
                float len=sqrtf(x*x+y*y);
                if(len<R-half-86||len>R+half+202)continue;
                float d=len-R;
                float h=fabsf(d)-half;
                float nx=x/len,ny=y/len;
                float side=d<0?-1:1;
                float rising=clamp01(-ny*side);
                float up=clamp01(.5f-.5f*ny);
                float length=side>0?(21+48*fabsf(nx)+79*rising+23*up):(16+13*rising);
                length*=pulse;
                if(h>length*1.58f+9)continue;
                float intensity=clamp01(amp*1.36f);
                float dist=max(h,0.f)/(length*(.15f+.85f*intensity));
                float vx=x-30*t*nx*side+24*noise(.013f*x+1.4f*t,.012f*y+2.2f*t);
                float vy=y+t*(137.f+50*up)-38*ny*side*t;
                float sway=noise(vx*.037f,vy*.017f);
                vx+=10*sway+7*noise(.049f*vx,.031f*vy+t);
                float n=noise(.031f*vx,.015f*vy)+.48f*noise(.068f*vx+12,.031f*vy-1.68f*t)+.23f*noise(.139f*vx,.080f*vy)+.10f*noise(.253f*vx,.148f*vy);
                float field=.42f+.445f*n+.072f*sway-dist;
                float reach=smooth01((1.38f-dist)*2.4f);
                float base=smooth01(.83f-dist*1.05f);
                float fire=clamp01((.58f+field*1.15f)*smooth01(.46f+field*4.25f)+.11f*base)*reach;
                float l=clamp01(1.f-abs(h)/(side>0?65.f:42.f));
                float glow=l*l;
                float red=clamp01(1.27f*fire+.29f*glow+.10f*base);
                float green=clamp01(.29f*fire*fire+.12f*glow-.09f);
                float blue=clamp01(.093f*red+.019f*quart(fire)*glow);
                float mask=smooth01((y+526.f)/65.f)*smooth01((468.f-y)/62.f)*smooth01((len-251.f)/23.f);
                F3 tint=F3{232*red,240*green,240*blue}*mask;
                auto old=out[i];
                F3 rgb={(float)((old>>16)&255),(float)((old>>8)&255),(float)(old&255)};
                if(h<0){
                    float edge=smooth01((h+20+9*n)/23.f);
                    float ir=.80f+.16f*n+.06f*sway;
                    float hotLine=clamp01(1-fabsf(h+4)*.18f);
                    F3 core={250,clamp01(.046f+.051f*n+.17f*edge+.07f*hotLine)*255,48+12*edge};
                    float k=clamp01((rgb.x+rgb.y)/119.f);
                    float amount=(.27f+.42f*edge)*k;
                    rgb+=amp*(core-rgb)*amount;
                    rgb+=F3{16,4,4}*(amp*ir*edge);
                }else{
                    float v=smooth01((h+.48f)*res);
                    rgb+=tint*(amp*v);
                }
                rgb*=1-.84f*smooth01((fabsf(x)-494.f)/46.f);
                auto px=__builtin_convertvector(simd_clamp(rgb+.5f,0.f,255.f),simd_uint3);
                out[i]=0xff000000|px.x<<16|px.y<<8|px.z;
            }
        }
    });
    // Individual embers are released at the upper and outer edges of the ring.
    for(int i=0;i<76;i++){
        double u=fmod(t*(.65+.54*seed01(i+45))+seed01(i+80)*4,1.);
        double a=-pi*.5+(seed01(40+i*21)-.5)*pi*1.47;
        double r=R+half+u*(40+seed01(i+758)*60);
        double x=cx+r*cos(a)+u*15*sin(t*6+i),y=cy+r*sin(a)-u*(55+71*seed01(i+156));
        double k=sin(u*pi)*amp*sm(231,291,y)*sm(0,35,x)*sm(1080,1045,x);
        double s=1.1+1.7*seed01(i+6);
        glow(x,y,4*s,0xff3800,.36*k);
        line(x,y,x+cos(a)*2,y-1-5*seed01(i+73),s,0xff4b27,.92*k);
    }
}
