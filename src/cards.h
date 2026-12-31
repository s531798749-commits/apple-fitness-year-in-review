static void icon(int which,double x,double y,double size,C a,C b,double opacity,double angle=0){
    if(opacity<.003)return;
    static NSArray* names=@[@"flame.fill",@"figure.run",@"figure.stand",@"flag.checkered.2.crossed",@"figure.walk",@"figure.strengthtraining.traditional"];
    static CGImageRef cache[6]={};
    if(!cache[which]){
        NSImage* im=[NSImage imageWithSystemSymbolName:names[which] accessibilityDescription:nil];
        if(!im)im=[NSImage imageWithSystemSymbolName:@"flag.fill" accessibilityDescription:nil];
        auto cfg=[NSImageSymbolConfiguration configurationWithPointSize:480 weight:NSFontWeightMedium];
        auto art=[im imageWithSymbolConfiguration:cfg];
        cache[which]=CGImageRetain([art CGImageForProposedRect:NULL context:nil hints:nil]);
    }
    auto img=cache[which];
    double w=CGImageGetWidth(img),h=CGImageGetHeight(img),q=size/max(w,h);
    push();move(x,y);rot(angle);CGContextScaleCTM(g,1,-1);alph(opacity);
    CGContextClipToMask(g,CGRectMake(-w*q*.5,-h*q*.5,w*q,h*q),img);
    grad(-size*.25,size*.42,size*.17,-size*.49,a,b);
    pop();
}
static void label(NSString* s,double x,double y,double size,C col,double alpha,double weight=.32,double spacing=0){
    txt(s,x,y+24*(1-alpha),size,col,alpha,weight,spacing);
}
static void rowNumber(NSString* value,NSString* unit,double x,double y,double sz,double unitSz,C shade,double opacity,
                      double f=0,double begin=0,double end=0,double target=0,bool decimal=false){
    if(opacity<.001)return;
    auto font=[NSFont monospacedDigitSystemFontOfSize:sz weight:.50];
    auto desc=[font.fontDescriptor fontDescriptorWithDesign:NSFontDescriptorSystemDesignRounded];
    if(desc)font=[NSFont fontWithDescriptor:desc size:sz];
    double kern=unit?-.035*sz:-5.8;
    NSDictionary *attr=@{NSFontAttributeName:font,NSKernAttributeName:@(kern)};
    auto format=[&](double v)->NSString*{return decimal?[NSString stringWithFormat:@"%.1f",v]:digit(round(v));};
    NSString *guide=target>0?format(target):value;
    double n=[guide sizeWithAttributes:attr].width;
    double u=unit?[unit sizeWithAttributes:@{NSFontAttributeName:[NSFont systemFontOfSize:unitSz weight:.32]}].width:0;
    double gap=unit?24:0;
    // Scale the entire row as one block, using its final value to keep the layout stable.
    double fit=min(1.,948./max(1.,n+u+gap));
    push();move(x,y);scale(fit);move(-x,-y);
    double width=n;
    if(target>0 && f<end+6){
        // Ease the layout when an extra digit appears. The value still lands on the original beat.
        width=0;
        for(int offset=-5;offset<=5;offset++){
            NSString *v=format(target*cut(f+offset,begin,end));
            width+=[v sizeWithAttributes:attr].width*(6-abs(offset))/36.;
        }
    }
    txt(value,x+(width-n-u-gap)*.5,y,sz,white,opacity,.50,kern,true,guide);
    if(unit)txt(unit,x+(width+gap)*.5,y+sz*.33-unitSz*.36,unitSz,shade,opacity,.38);
    pop();
}
#include "trends.h"
static void activity(double f){
    double t=f/60.;
    double enter=report::hasBody?430:308,stop=report::hasBody?476:422;
    double one=held(f,enter,664,24,18);
    double two=held(f,669,883,20,17);
    double pulse=0.5+0.5*sin((f-470)*twopi/100.);
    double center=held(f,report::hasBody?454:344,664,24,18);

    icon(0,540,681,195*(1+.049*pulse+.02*sin(5*t)),0xff758c,0xff0047,center);
    icon(0,540,609,118+4*sin((f-700)*twopi/104.),0xff6947,0xf90037,two);
    if(report::textless)return;
    label(tr(@"活动", @"Move"),540,737+134,59,white,center,.35,2);
    double v=cut(f,enter,stop);
    if(report::haveEnergy)rowNumber(digit(round(report::moveKcal*v)),tr(@"千卡", @"kcal"),540,1287,156,49,pink,one,f,enter,stop,report::moveKcal);
    else label(tr(@"暂无活动数据", @"No active energy data"),540,1287,60,gray,one);
    label(tr(@"全年累计消耗", @"Active calories this year"),540,205,49,white,center,.31,2);
    months(t,report::hasBody?7.23:5.26,664./60.,false);
    label(tr(@"活动消耗最高的一天", @"Most active calories in a day"),540,180,53,white,two,.39,1);
    label(report::haveEnergy?fitnessDate(report::peakMonth,report::peakDay):tr(@"暂无记录", @"No data"),540,756,94,white,two,.47,-1.5);
    label(num(report::year),540,891,45,gray,two,.25,2);
    if(report::haveEnergy)rowNumber(digit(report::peakKcal),tr(@"千卡", @"kcal"),540,1287,172,54,pink,two);
    if(two>0 && report::peakKcal){
        int count=lengths[report::peakMonth-1], peak=report::peakDay-1;
        double maximum=energy[report::peakStart+peak];
        for(int j=0;j<count;j++){
            double h=energy[report::peakStart+j]/maximum*150*ease((t-11.15-j*.019)/.72);
            double x=134+812.*j/max(1,count-1);
            if(j==peak){
                glow(x,1582-h,56,pink,.23*two);
                disk(x,1582-h-23,7,white,two);
            }
            line(x,1582,x,1582-h,14,pink,two*(j==peak?1:.40));
            if(j==peak||((j==0||j==14||j==count-1)&&abs(j-peak)>=2))txt(num(j+1),x,1641,31,j==peak?white:gray,two,.26);
        }
        label(video::english?[NSString stringWithFormat:@"Daily active calories · %@",monthName(report::peakMonth)]:[NSString stringWithFormat:@"%d 月每日活动消耗",report::peakMonth],540,1709,34,gray,two,.18,1);
    }
}
#include "motion.h"
static void exercise(double f){
    double one=held(f,841,1061,22,18),two=held(f,1129,1429,14,18);
    double p=cut(f,843,937);
    figures::strength(f);
    if(report::textless)return;
    label(tr(@"锻炼", @"Exercise"),540,666,54,white,held(f,841,983,22,17),.34,1.5);
    rowNumber(digit(round(report::sessions*p)),tr(@"次", workouts(report::sessions)),540,983,video::english?185:204,video::english?48:56,lime,one,f,843,937,report::sessions);
    label(elapsed(report::runMinutes),540,1153,58,white,one,.33);
    if(f>820&&f<1080)dotCalendar(f/60);
    label(video::english?[NSString stringWithFormat:@"%d active %@",report::totalDays,report::totalDays==1?@"day":@"days"]:[NSString stringWithFormat:@"全年运动 %d 天",report::totalDays],540,1684,45,white,held(f,914,1058,17,15),.28);
    label(num(report::sessions),540,450,137,white,two,.51,-5);
    label(tr(@"次锻炼", workouts(report::sessions)),540,580,43,lime,two,.29,1);
    label(elapsed(report::runMinutes),540,894,53,white,held(f,1086,1429,19,18),.36);
    auto labels=activityLabels();
    int beatOn[]={1093,1112,1136,1160,1185};
    int rows=(int)report::counts.size();
    for(int i=0;i<rows;i++){
        double a=held(f,beatOn[i]-9,1420-i*2,16,18);
        if(a<=0)continue;
        double y=1058+(rows==5?157:184)*i+37*(1-a);
        symbol(i,180,y,a);
        aligned(labels[i],275,y-25,video::english?43:48,white,a,.37);
        aligned(elapsed(report::minutes[i]),275,y+42,36,gray,a,.18);
        aligned([NSString stringWithFormat:tr(@"%d 次",@"%d×"),report::counts[i]],954,y,54,lime,a,.39,true);
        if(i+1<rows){double y0=y+(rows==5?82:97);line(275,y0,952,y0,1.6,0x36353a,a);}
    }
}
static void facet(initializer_list<CGPoint> shape,C c,double a){
    auto start=shape.begin();
    CGContextBeginPath(g);CGContextMoveToPoint(g,start->x,start->y);
    for(auto p:shape)CGContextAddLineToPoint(g,p.x,p.y);
    CGContextClosePath(g);fill(c,a);CGContextFillPath(g);
}
#include "fracture.h"
static void medalBack(double f){
    double k=medal(f);
    if(k<.001)return;
    push();move(540,492+156*k);alph(k);scale(.72+.28*k);
    for(int s:{-1,1}){
        push();CGContextScaleCTM(g,s,1);
        double top=-190-208*k;
        CGContextBeginPath(g);
        CGContextMoveToPoint(g,-79,-162);CGContextAddLineToPoint(g,44,top);
        CGContextAddLineToPoint(g,206,top);CGContextAddLineToPoint(g,71,-142);
        CGContextClosePath(g);CGContextClip(g);
        grad(38,top,28,-115,s==1?0x219ffc:0x10e9ff,s==1?0x063c73:0x0366ae);
        for(int j=0;j<19;j++)line(49+j*9,top,-73+j*8,-160,1.2,0xffffff,.19);
        line(67,top,-54,-160,7,0xb6faff,.52);
        line(179,top,47,-160,7,0xb6faff,.52);
        pop();
    }
    disk(0,0,177,0x001c30);
    glow(-48,-53,179,0x007ebc,.37);
    arc(0,0,132,0,twopi,3,0xb4faff,.53);
    pop();
}
static void standing(double f){
    double a=held(f,1567,1783,24,17);
    figures::marathon(f);
    if(!report::textless){
        label(tr(@"站立", @"Stand"),540,829,60,white,a,.38,2);
        label(tr(@"全年累计步数", @"Total steps this year"),540,960,44,gray,a,.23,1);
        double v=cut(f,1567,1669);
        if(report::haveSteps)rowNumber(digit(round(v*report::stepTotal)),nil,540,1128,158,0,ice,a,f,1567,1669,report::stepTotal);
        else label(tr(@"暂无步数记录", @"No steps recorded"),540,1128,72,white,a);
        if(report::haveSteps)label(tr(@"步（估算）", @"steps (estimated)"),540,1284,43,ice,a,.31);
        months(f/60,26.22,29.7,true);
    }
    double k=medal(f);
    if(k>0){
        double y=492+156*k;

        double u=cut(f,1908,1976);
        if(u>0&&u<1){
            push();move(540,y);CGContextAddEllipseInRect(g,box(0,0,243));
            CGContextClip(g);rot(.33);
            double offset=-346+692*u;
            auto left=gradient(0xffffff,0xffffff,0,.21),right=gradient(0xffffff,0xffffff,.21,0);
            CGContextDrawLinearGradient(g,left,{offset-86,0},{offset,0},0);
            CGContextDrawLinearGradient(g,right,{offset,0},{offset+49,0},0);
            CGGradientRelease(left);CGGradientRelease(right);pop();
        }
    }
    if(report::textless)return;
    double m=held(f,1806,2094,20,15),n=held(f,1848,2094,15,14);
    if(!report::haveDistance){label(tr(@"暂无步行与跑步距离", @"No walking or running distance"),540,1163,54,gray,m);return;}
    label([NSString stringWithFormat:tr(@"步行与跑步共约 %@ 公里", @"Walking & running · %@ km"),digit(report::footKm)],540,1032,52,white,m,.33);
    label(tr(@"相当于", @"Equivalent to"),540,1163,43,gray,n,.25,1);
    double value=report::marathonCount*cut(f,1848,1930);
    rowNumber([NSString stringWithFormat:@"%.1f",value],tr(@"个全马",report::marathonCount==1?@"marathon":@"marathons"),540,1354,video::english?194:215,video::english?46:56,ice,n,f,1848,1930,report::marathonCount,true);
    label(tr(@"全程马拉松  ·  42.195 公里", @"One marathon  ·  42.195 km"),540,1591,37,gray,n,.2);
}
void drawScene(CGContextRef ctx,double t){
    g=ctx;const double now=round(t*60.);
    const double f=poseFrame(now);
    if(f>=1772&&f<=2113)medalBack(f);
    orbit(t,f);
    if(f>509 && f<725){
        auto p=cadence::scene(0,now,f);
        fire(f,p.x,p.y,p.r,p.w,now);
    }
    if(f>=1093 && f<1430){
        fracture(f,cadence::scene(1,now,f));
        if(now>=cadence::greenIn)orbit(t,f,true);
    }
    if(!report::textless)trends::render(now);
    if(!report::textless && now<322){
        label(num(report::year),540,1304,199,white,report::hasBody?held(now,30,187,30,23):held(now,40,286,30,23),.52,-6);
        label(tr(@"苹果健身年度报告",@"Apple Fitness Year in Review"),540,1485,video::english?58:68,white,report::hasBody?held(now,42,189,30,23):held(now,52,288,30,23),.4,2);
        label(video::english?[NSString stringWithFormat:@"Jan 1   —   %@",fitnessDate(report::endMonth,report::endDay)]:[NSString stringWithFormat:@"01.01   —   %02d.%02d",report::endMonth,report::endDay],540,1614,36,gray,report::hasBody?held(now,54,191,30,23):held(now,64,290,30,23),.21,2);
    }
    if(now>=300&&now<884)activity(now);
    if(f>809&&f<1470)exercise(f);
    if(f>1540&&f<2120)standing(f);
    if(!report::textless && f>=2181){
        double out=1-sm(2314,2352,f);
        double lead=sm(2181,2195,f);
        NSString *line=report::sessions?[NSString stringWithFormat:@"%d 次运动，每一次都算数",report::sessions]:@"每一步都算数";
        if(video::english){
            line=report::sessions?[NSString stringWithFormat:@"%d %@. Each one counts.",report::sessions,workouts(report::sessions)]:@"Every step counts.";
        }
        txt(line,540,1281+24*(1-lead),49,white,lead*out,.29,.4);
        double in=sm(2191,2211,f);
        txt([NSString stringWithFormat:tr(@"%d 见", @"See you in %d"),report::year+1],540,1430+29*(1-in),video::english?102:129,white,in*out,.5,-3);
        double note=sm(2205,2223,f);
        txt(tr(CREDIT,CREDIT_EN),540,1579+15*(1-note),36,0xb2b2bb,note*out,.18,0);
    }
}
