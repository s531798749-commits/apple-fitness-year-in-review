#import <AppKit/AppKit.h>
#include "language.h"
#import <CoreText/CoreText.h>
#include <fstream>
#include <array>
using namespace std;
using C=unsigned int;
const C white=0xf5f5f7,gray=0xaaaab1,pink=0xff2868,lime=0xb2ff10,ice=0x35eafa;
const double pi=M_PI,twopi=pi*2;
CGContextRef g;
static double sat(double u){return max(0.,min(1.,u));}
static double mix(double a,double b,double t){return a+(b-a)*t;}
static double sm(double start,double end,double t){double a=sat((t-start)/(end-start));return a*a*(3-2*a);}
static double ease(double t){return 1-pow(1-sat(t),4);}
static double beat(double time){double f=fmod(time-21.568+100*.59555,.59555);return exp(-f*9);}
static double r(C c){return (c>>16)/255.;}
static double gr(C c){return ((c>>8)&255)/255.;}
static double b(C c){return (c&255)/255.;}
static void fill(C c,double a=1){CGContextSetRGBFillColor(g,r(c),gr(c),b(c),sat(a));}
static void stroke(C c,double a=1){CGContextSetRGBStrokeColor(g,r(c),gr(c),b(c),sat(a));}
static void push(){CGContextSaveGState(g);}
static void pop(){CGContextRestoreGState(g);}
static void move(double x,double y){CGContextTranslateCTM(g,x,y);}
static void scale(double z){CGContextScaleCTM(g,z,z);}
static void rot(double a){CGContextRotateCTM(g,a);}
static void alph(double a){CGContextSetAlpha(g,sat(a));}
static CGRect box(double x,double y,double s){return CGRectMake(x-s,y-s,2*s,2*s);}
static void disk(double x,double y,double radius,C color,double a=1){fill(color,a); CGContextFillEllipseInRect(g,box(x,y,radius));}
static void arc(double x,double y,double radius,double st,double en,double width,C color,double a=1){
    if(en-st<.0001)return;stroke(color,a);CGContextSetLineWidth(g,width);CGContextSetLineCap(g,kCGLineCapRound);CGContextBeginPath(g);CGContextAddArc(g,x,y,radius,st,en,0);CGContextStrokePath(g);
}
static void line(double x,double y,double X,double Y,double width,C c,double a=1){
    stroke(c,a);CGContextSetLineWidth(g,width);CGContextSetLineCap(g,kCGLineCapRound);
    CGContextBeginPath(g);CGContextMoveToPoint(g,x,y);CGContextAddLineToPoint(g,X,Y);CGContextStrokePath(g);
}
static CGGradientRef gradient(C c,C d,double a=1,double aa=1){
    static CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGFloat cols[]={r(c),gr(c),b(c),a,r(d),gr(d),b(d),aa};
    return CGGradientCreateWithColorComponents(cs,cols,nullptr,2);
}
static void grad(double x,double y,double X,double Y,C a,C b){
    CGGradientRef grad=gradient(a,b);
    CGContextDrawLinearGradient(g,grad,{x,y},{X,Y},3);CGGradientRelease(grad);
}
static void glow(double x,double y,double radius,C c,double alpha){
    CGGradientRef grad=gradient(c,c,alpha,0);
    CGContextDrawRadialGradient(g,grad,{x,y},0,{x,y},radius,0);CGGradientRelease(grad);
}
static NSString* num(int n){return [NSString stringWithFormat:@"%d",n];}
static void txt(NSString* s,double x,double y,double size,C c=white,double a=1,double weight=.48,double kern=0,bool mono=false,NSString* guide=nil){
    if(a<.002)return;
    push();
    NSFont *font=mono?[NSFont monospacedDigitSystemFontOfSize:size weight:weight]:[NSFont systemFontOfSize:size weight:weight];
    if(size>=70){
        NSFontDescriptor *desc=[font.fontDescriptor fontDescriptorWithDesign:NSFontDescriptorSystemDesignRounded];
        NSFont* alt=desc?[NSFont fontWithDescriptor:desc size:size]:nil;
        if(alt)font=alt;
    }
    NSDictionary* attr=@{NSFontAttributeName:font,NSKernAttributeName:@(kern),(__bridge id)kCTForegroundColorFromContextAttributeName:@YES};
    NSAttributedString* string=[[NSAttributedString alloc] initWithString:s attributes:attr];
    CTLineRef line=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)string);
    CGRect bounds=CTLineGetBoundsWithOptions(line,kCTLineBoundsUseGlyphPathBounds);
    move(x,y);CGContextScaleCTM(g,1,-1);
    CGContextSetTextMatrix(g,CGAffineTransformIdentity);
    if(guide){
        // Keep a consistent baseline and right alignment through changes in digit count.
        NSAttributedString* reference=[[NSAttributedString alloc] initWithString:guide attributes:attr];
        CTLineRef stable=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)reference);
        CGRect fixed=CTLineGetBoundsWithOptions(stable,kCTLineBoundsUseGlyphPathBounds);
        double width=CTLineGetTypographicBounds(line,nullptr,nullptr,nullptr);
        double right=CTLineGetTypographicBounds(stable,nullptr,nullptr,nullptr)-CGRectGetMidX(fixed);
        CGContextSetTextPosition(g,right-width,-CGRectGetMidY(fixed));
        CFRelease(stable);
    }else CGContextSetTextPosition(g,-CGRectGetMidX(bounds),-CGRectGetMidY(bounds));
    fill(c,a); CTLineDraw(line,g);CFRelease(line);
    pop();
}
static void title(NSString* label,double y,double s,double time,double delay,C col=white,double kern=1,double wt=.42){
    double enter=ease((time-delay)/.84);
    txt(label,540,y+52*(1-enter),s,col,sm(delay,delay+.48,time),wt,kern);
}
#include "band.h"
static double cut(double t,double a,double b){double x=sat((t-a)/(b-a));return x*x*x*(10+x*(-15+6*x));}
static double window(double t,double a,double b,double len=.52){return sm(a,a+len,t)*(1-sm(b-len,b,t));}
static double shape(double a,double b,double c,double t){return mix(a,b,sm(0,c,t));}
static double bright(double t){return .5+.5*cos((t-22.7)*twopi/.5688);}
static NSString* digit(int a){
    if(a<1000)return num(a);
    if(a<1000000)return [NSString stringWithFormat:@"%d,%03d",a/1000,a%1000];
    return [NSString stringWithFormat:@"%d,%03d,%03d",a/1000000,a/1000%1000,a%1000];
}
static void word(NSString* s,double y,double sz,C col,double t,double begin,double end,double weight=.39,double kern=0,double len=.48){
    double a=sm(begin,begin+len,t),b=sm(end-len,end,t);
    txt(s,540,y+(1-a)*39-b*27,sz,col,a*(1-b),weight,kern);
}
#include "report.h"
#include "arrange.h"
using report::energy;
using report::steps;
using report::lengths;
static NSString* elapsed(int minutes){
    return [NSString stringWithFormat:tr(@"%d 小时 %d 分钟", @"%d hr %d min"),minutes/60,minutes%60];
}
static void months(double t,double begin,double end,bool distance){
    double a=window(t,begin,end,.48);
    if(a<=0)return;
    const auto& data=distance?steps:report::monthEnergy;
    double top=*max_element(data.begin(),data.end());
    if(top<=0)return;
    C c=distance?ice:pink;
    double base=distance?1510:1572;
    for(int i=0;i<12;i++){
        double x=144+i*72;
        bool fast=report::hasBody&&!distance;
        double h=146*data[i]/top*ease((t-begin-(fast?.024:.045)*i)/(fast?.51:.82));
        if(h>1){
            line(x,base,x,base-h,34,c,.93*a);
            line(x,base-h,x,base-h*.81,34,white,.08*a);
        }
        txt(video::english?monthName(i+1):num(i+1),x,base+67,video::english?25:30,gray,a,.26);
    }
    txt(distance?tr(@"每月步数", @"Steps by month"):tr(@"每月活动消耗", @"Active calories by month"),540,base+135,34,gray,a,.16,1);
}
static void dotCalendar(double t){
    double opacity=window(t,14.08,17.71,.45),show=cut(t,14.08,15.83);
    int j=0;
    for(int m=0;m<12;m++){
        double y=1276+m*28;
        txt([NSString stringWithFormat:@"%02d",m+1],132,y,23,0xb2b2ba,opacity,.25,0,true);
        for(int d=0;d<lengths[m];d++,j++){
            int v=report::days[j];double x=184+d*25.5;
            double p=sm(j,j+20,show*(report::days.size()+20));
            disk(x,y,5.4,0x292931,opacity);
            if(p>0&&v){
                disk(x,y,7.2+sin(p*pi)*4,lime,p*opacity*.94);
                if(v>1)disk(x,y,3.5,0x000000,p*opacity);
            }
        }
    }
}
static void symbol(int i,double x,double y,double a){
    static NSArray* symbols=@[@"figure.strengthtraining.traditional",@"figure.hiking",@"figure.stairs",@"bicycle",@"figure.mixed.cardio"];
    static CGImageRef art[5]={};
    if(!art[i]){
        NSImage* original=[NSImage imageWithSystemSymbolName:symbols[i] accessibilityDescription:nil];
        NSImageSymbolConfiguration* config=[NSImageSymbolConfiguration configurationWithPointSize:128 weight:NSFontWeightMedium];
        NSImage* im=[original imageWithSymbolConfiguration:config];
        if(im)art[i]=CGImageRetain([im CGImageForProposedRect:NULL context:nil hints:nil]);
    }
    disk(x,y,59,0x172305,a);
    if(art[i]){
        double w=CGImageGetWidth(art[i]),h=CGImageGetHeight(art[i]);
        double z=70/max(w,h);
        push();move(x,y);CGContextScaleCTM(g,1,-1);
        auto q=CGRectMake(-.5*w*z,-.5*h*z,w*z,h*z);
        CGContextClipToMask(g,q,art[i]);fill(lime,a);CGContextFillRect(g,q);pop();
    }else txt(num(i+1),x,y,52,lime,a);
}
static void aligned(NSString* s,double x,double y,double size,C c,double opacity,double wt,bool right=false){
    NSFont* font=[NSFont systemFontOfSize:size weight:wt];
    double w=[s sizeWithAttributes:@{NSFontAttributeName:font}].width;
    txt(s,x+(right?-1:1)*w*.5,y,size,c,opacity,wt);
}
#include "cards.h"
NSImage* iconImage(){
    CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    g=CGBitmapContextCreate(nullptr,1080,1080,8,4320,space,(CGBitmapInfo)kCGImageAlphaPremultipliedFirst|(CGBitmapInfo)kCGBitmapByteOrder32Little);
    CGColorSpaceRelease(space);
    CGContextTranslateCTM(g,0,1080);CGContextScaleCTM(g,1,-1);
    for(int j=2;j>=0;j--)ring(j,540,540,(375-108*j)*1.22,96*1.22,1,0,0,0,1,1.65+j*.85,1);
    CGImageRef art=CGBitmapContextCreateImage(g);CGContextRelease(g);g=nullptr;
    NSImage *image=[[NSImage alloc]initWithCGImage:art size:NSMakeSize(1080,1080)];
    CGImageRelease(art);return image;
}
