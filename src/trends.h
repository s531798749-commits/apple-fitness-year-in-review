// First and latest observations are kept at the two ends. The interior line
// follows weekly medians. Smooth each interval without overshooting a measurement.
namespace trends {
using report::Trend;
static double slope(const Trend &z,int i){
    const auto* p=z.pts.data();
    if(i<=0||i>=z.size-1)return 0;
    double a=(p[i].v-p[i-1].v)/(p[i].d-p[i-1].d);
    double b=(p[i+1].v-p[i].v)/(p[i+1].d-p[i].d);
    return a*b<=0?0:2*a*b/(a+b);
}
static void plot(const Trend &z,double base,C tint,double advance,double alpha,double f){
    if(advance<=0||alpha<.005||z.size<2)return;
    const auto* pts=z.pts.data();
    double bottom=pts[0].v,top=bottom;
    for(int i=1;i<z.size;i++){
        bottom=min(bottom,pts[i].v);top=max(top,pts[i].v);
    }
    double span=max(top-bottom,1.);
    double left=128,right=952,dx=(right-left)/pts[z.size-1].d;
    auto X=[&](int i){return left+pts[i].d*dx;};
    auto Y=[&](double v){return base-125-159*(v-(bottom+top)*.5)/span;};
    double cursor=mix(left,right,advance),cy=Y(pts[0].v);
    // Muted baseline, three short calendar guides, and a left-to-right reveal.
    line(left,base,right,base,2.2,0x323237,alpha);
    for(int k=1;k<=3;k++){
        double x=mix(left,right,k*.25);
        line(x,base,x,base-209,1.7,0x26262a,.67*alpha);
    }
    CGMutablePathRef path=CGPathCreateMutable();
    CGPathMoveToPoint(path,nullptr,left,cy);
    double lastX=left;
    for(int i=0;i<z.size-1;i++){
        double sx=X(i),ex=X(i+1);
        if(cursor<=sx)break;
        double step=pts[i+1].d-pts[i].d;
        double start=pts[i].v,end=pts[i+1].v;
        double m0=step*slope(z,i),m1=step*slope(z,i+1);
        double stop=min(cursor,ex);
        int samples=max(1,(int)ceil((stop-sx)/2.6));
        for(int j=1;j<=samples;j++){
            lastX=mix(sx,stop,double(j)/samples);
            double u=(lastX-sx)/(ex-sx);
            double v=mix(start,end,u*u*(3-2*u))+u*(1-u)*((1-u)*m0-u*m1);
            cy=Y(v);
            CGPathAddLineToPoint(path,nullptr,lastX,cy);
        }
    }
    push();
    CGContextAddPath(g,path);
    CGContextAddLineToPoint(g,lastX,base);
    CGContextAddLineToPoint(g,left,base);CGContextClosePath(g);
    CGContextClip(g);
    auto shade=gradient(tint,tint,.31*alpha,.005*alpha);
    CGContextDrawLinearGradient(g,shade,{0,base-211},{0,base},kCGGradientDrawsBeforeStartLocation);
    CGGradientRelease(shade);pop();
    push();CGContextAddPath(g,path);stroke(tint,alpha);
    CGContextSetLineJoin(g,kCGLineJoinRound);CGContextSetLineCap(g,kCGLineCapRound);
    CGContextSetLineWidth(g,8);CGContextStrokePath(g);pop();
    CGPathRelease(path);
    disk(left,Y(pts[0].v),10.5,tint,alpha);
    disk(left,Y(pts[0].v),5,0,alpha);
    const double pulse=sm(320,342,f)*(.5+.5*sin((f-321)*twopi/83.));
    glow(lastX,cy,40+13*pulse,tint,alpha*(.38+.13*pulse));
    disk(lastX,cy,15,tint,alpha);
    disk(lastX,cy,8.8,0xffffff,alpha);
}
static void panel(const Trend &z,bool fat,double y,double f,int delay){
    if(!z.count)return;
    double a=held(f,191+delay,430,21,16);
    if(a<.002)return;
    C tint=fat?0x42dcff:0xadf918;
    push();move(0,y+29*(1-cut(f,191+delay,215+delay))-25*cut(f,414,430));
    auto format=[&](double v){return [NSString stringWithFormat:fat?@"%.1f%%":@"%.1f",v];};
    auto dateText=fitnessDate;
    NSString* title=fat?tr(@"体脂率", @"Body Fat"):tr(@"体重", @"Weight");
    NSString* unit=fat?tr(@"个百分点", @"percentage points"):tr(@"公斤", @"kg");
    aligned(title,123,0,57,tint,a,.47);
    if(z.count==1){
        aligned(dateText(z.em,z.ed),957,0,42,gray,a,.34,true);
        txt([NSString stringWithFormat:@"%@%@",format(z.final),fat?@"":tr(@" 公斤", @" kg")],540,181,118,white,a,.5,-2);
        txt(tr(@"仅一天有记录", @"One day recorded"),540,351,41,gray,a,.24);
        pop();return;
    }
    double finish=sm(198+delay,217+delay,f)*a;
    NSString* delta=z.delta==0?tr(@"持平", @"No change"):[NSString stringWithFormat:@"%@%.1f %@",z.delta<0?@"−":@"+",abs(z.delta),unit];
    aligned(delta,957,0,video::english && fat?39:48,tint,finish,.42,true);
    double size=fat?119:136;
    if(max(z.initial,z.final)>=100)size-=19;
    txt(format(z.initial),291,138,size,0xb2b2bc,a,.46,-size*.032,true);
    txt(format(z.final),789,138,size,white,finish,.53,-size*.032,true);
    double u=sm(195+delay,214+delay,f);
    double tip=575-73*(1-u);
    line(505,138,tip,138,9.5,0x78787f,a*u);
    line(tip-25,113,tip,138,9.5,0x78787f,a*u);
    line(tip-25,163,tip,138,9.5,0x78787f,a*u);
    plot(z,448,tint,sm(203+delay,331+delay,f),a,f);
    aligned(dateText(z.sm,z.sd),124,505,35,gray,a,.28);
    aligned(dateText(z.em,z.ed),956,505,35,gray,a,.28,true);
    pop();
}
static void render(double f){
    if(!report::hasBody||f<191||f>430)return;
    double a=held(f,205,416,24,18);
    txt(tr(@"身体变化", @"Body Trends"),video::english?650:608,240+14*(1-a),video::english?61:79,white,a,.46,1.8);
    bool both=report::weight.count&&report::fat.count;
    panel(report::weight,false,both?461:746,f,0);
    panel(report::fat,true,both?1123:746,f,both?5:0);
}
}
