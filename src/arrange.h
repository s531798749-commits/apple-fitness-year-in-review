static double frame(double f){return f/60.;}
static double range(double v,double start,double finish){return sat((v-start)/(finish-start));}
// Preserve the fast approach, brake over the last few frames and reach zero
// travel speed on the drum hit. The shared scale rebound runs independently.
static double arrive(double f,double start,double finish){
    double u=range(f,start,finish);
    return u*u*(1.45-.45*u)+1.55*pow(u,10)*(1-u);
}
static double bump(double f,double k,double decay=13){
    if(f<k)return 0;
    double s=(f-k)/decay;
    return s>2?0:sin(pi*s)*exp(-s*2.3);
}
static double kick(double f,double k,double l=8){
    double u=(f-k)/l;
    return u<=-1||u>=2?0:(u<0?sm(-1,0,u):1-sm(0,2,u));
}
static double held(double f,double start,double stop,double a=17,double b=14){
    return sm(start,start+a,f)*(1-sm(stop-b,stop,f));
}
#include "fire.h"
struct Pose3 {
    double x,y,r,w,tilt,roll,turn,opacity;
    Pose3 blend(const Pose3 &o,double u) const {
        return {mix(x,o.x,u),mix(y,o.y,u),mix(r,o.r,u),mix(w,o.w,u),mix(tilt,o.tilt,u),mix(roll,o.roll,u),mix(turn,o.turn,u),mix(opacity,o.opacity,u)};
    }
};
static const double originY=826;
static double medal(double f){return cut(f,1772,1848)*(1-cut(f,2079,2113));}
static Pose3 getPose(int i,double f){
    double R=375-108*i, A=96;
    double cY=724+102*cut(f,188,248)-68*cut(f,2113,2181);
    Pose3 p{540,cY,R,A,1,0,0,1};
    if(report::hasBody && f>=112 && f<414){
        // Dock the original rings in the title of the body-measurements scene.
        double dock=cut(f,112,154),depart=cut(f,348,381);
        double groupScale=mix(1.,.195,dock);
        p.x=mix(540.,342.,dock)-40*sin(pi*dock);
        p.y=mix(724.,240.,dock);
        p.r*=groupScale;p.w*=groupScale;
        p.turn=(i-1)*.39*sin(pi*dock);
        if(i==0){
            p.x=mix(p.x,540.,depart)+42*sin(pi*depart);
            p.y=mix(p.y,737.,depart);
            p.r=mix(p.r,R,depart);
            p.w=mix(p.w,A,depart);
            p.tilt-=.094*sin(pi*depart);
            p.roll+=.18*sin(pi*depart);
            p.turn+=twopi*depart+.02*sin(.058*f)*depart;
            double pulse=.022*kick(f,381,5.8)-.018*bump(f,381,12);
            p.r*=1+pulse;p.w*=1+pulse;
        }else{
            double v=cut(f,348+(i-1)*2,380+(i-1)*3);
            p.x+=v*908;
            p.y+=v*(i==1?475:38)+130*sin(pi*v);
            p.roll=(i==1?.66:-.72)*v;
            p.tilt-=.4*v;
            p.turn+=(i==1?2.6:-2.8)*v;
            p.r*=1+1.9*v;p.w*=1+1.9*v;
            p.opacity=1-sm(.46,.96,v);
        }
        return p;
    }
    if(f<188){
        double a=1-cut(f,-12,86);
        p.y+=195*a+(i-1)*310*a;
        p.r*=1+.13*a;
        p.roll=-.28*a;
        p.turn=-(2.85-i*.8)*a;
        p.tilt=1-.57*a;
        p.x+=a*(1-i)*45;
    }else if(f<=783){
        // MOVE — rings chase the leading arrow, then wind back together.
        bool entering=f<=480;
        double u=entering?cut(f,188,247):1-arrive(f,725,783);
        double bow=sin(pi*u);
        if(i==0){
            p.y=mix(p.y,737,u)-65*bow;
            p.tilt-=.125*bow;
            p.roll=.25*bow;
            p.turn=twopi*(entering?u:cut(f,725,783));
            p.x-=30*bow;
        }else{
            double dir=i==1?1:-1;
            double v=entering?cut(f,188+4*(i-1),246):1-arrive(f,725+3*(2-i),783);
            p.x+=v*1065;
            p.y+=dir*(208*sin(v*pi)+170*v)-110*v;
            p.roll=dir*.55*v;
            p.tilt-=.45*v;
            p.turn=dir*2.8*v;
            p.opacity=1-sm(.68,.98,v);
        }
    }else if(f>=786&&f<=1499){
        // EXERCISE — bend, drive upward, and land with a small spring.
        bool launch=f<1200;
        double u=launch?cut(f,786,842):1-arrive(f,1431,1499);
        double lift=sin(pi*u);
        double squat=launch?kick(f,800,13):0;
        double table=cut(f,1051,1093)*(1-cut(f,1410,1465));
        if(i==1){
            p.y=mix(p.y,537,u)+95*squat-100*lift-46*table+27*bump(f,842);
            p.tilt-=.22*lift;
            p.turn=-.67*lift+.22*squat;
        }else{
            double side=i==0?-1:1;
            p.x+=side*1080*u;
            p.y+=104*squat-170*lift+90*u;
            p.tilt-=.42*lift;
            p.roll=side*lift*.86;
            p.turn=side*1.98*u;
            p.opacity=1-sm(.72,1,u);
        }
    }else if(f>=1499){
        // STAND — vertical lift, a medal reveal, then three ripples land together.
        bool launch=f<2030;
        double u=launch?cut(f,1506,1567):1-arrive(f,2113,2181);
        double bow=sin(pi*u);
        if(i==2){
            p.y=mix(p.y,492,u)-103*bow+156*medal(f);
            p.turn=0;
            p.tilt-=.13*bow;
            p.r+=34*medal(f);
            p.w+=5*medal(f);
        }else{
            if(launch){
                double lift=.54*u+.46*sm(1506,1567,f);
                p.y+=lift*(i==0?1620:1330);
                p.tilt-=.49*bow;
                p.roll=(i==0?-.28:.28)*bow;
                p.turn=(i==0?-1:1)*bow;
                p.opacity=1-sm(.55,.94,u);
            }else{
                double v=1-arrive(f,i==0?2113:2107,2181);
                double s=sin(pi*v);
                p.y+=v*(i==0?1460:1050);
                p.x+=(i==0?-1:1)*s*106;
                p.tilt-=(i==0?.55:.43)*s;
                p.roll=(i==0?-1:1)*s*.30;
                p.turn=(i==0?1:-1)*v*1.75;
                p.opacity=1-sm(.76,1,v);
            }
        }
    }
    if(i==0 && f>=509 && f<=725){
        p.r-=36*heat(f);
        p.y+=11*heat(f);
    }
    if(i==1 && f>=1051 && f<1431){
        double load=sm(1051,1082,f)*(1-cut(f,1082,1093));
        p.r-=26*load;
        p.w+=9*load;
        p.y+=18*load;
    }
    double hit=0;
    if(i==0 && f>=247 && f<725){
        p.turn=.116*sin(pi*cut(f,509,565))+.02*sin(f*.058)*held(f,247,725);
    }
    if(i==1 && f>=842 && f<1431)p.turn=.08*sin(pi*cut(f,1051,1093))+.018*sin(.05*f)*held(f,842,1431);
    if(i==2 && f>1567 && f<2079)p.turn=.015*sin(.05*f)*held(f,1567,2079);

    for(double mark:{86.,247.,783.,842.,1499.,1567.,2181.}){
        hit+=(mark==2181?.046:.028)*kick(f,mark,5.8);
        hit-=(mark==2181?.041:.025)*bump(f,mark,12);
    }
    p.r*=1+hit;p.w*=1+hit;
    p.opacity*=1-sm(2314,2352,f);
    return p;
}
// Retain the original trajectories. Evaluate them at fractional positions for each output frame.
// The opening cues use the blue medal's 205-frame lead and 76-frame transformation.
static double poseFrame(double now){
    struct Mark {double time,pose;};
    static constexpr Mark marks[]={
        {0,0},{108,86},{152,112},{228,154},{396,348},{472,381},{505,414},
        {635,509},{711,549},{811,691},{849,725},{898,783},{901,786},{945,842},
        {1273,1170},{1467,1388},{1510,1431},{1555,1499},{1559,1506},{1602,1567},
        {2114,2079},{2143,2113},{2199,2181},{2235,2223},{2314,2314},{2352,2352}
    };
    if(!report::hasBody && now<505){
        if(now<=108)return now*86./108;
        if(now<=280)return 86+(now-108)*102./172;
        if(now<=356)return 188+(now-280)*59./76;
        return 247+(now-356)*167./149;
    }
    for(int i=1;i<int(sizeof(marks)/sizeof(marks[0]));++i){
        auto a=marks[i-1],b=marks[i];
        if(now<=b.time)return a.pose+(b.pose-a.pose)*(now-a.time)/(b.time-a.time);
    }
    return now;
}
#include "cadence.h"
static void orbit(double t,double f,bool finishFracture=false){
    double now=round(t*60.);
    bool healing=now>=cadence::greenIn && f<1430;
    for(int j=2;j>=0;j--){
        // The fracture layer clears its own background. Restore the two arriving
        // companions on top only while the green rim is finishing its repair.
        if(healing && ((j==1)==finishFracture))continue;
        const auto p=cadence::scene(j,now,f);
        ring(j,p.x,p.y,p.r,p.w,p.tilt,p.roll,p.turn,0,p.opacity,
             t*.75+j*.85+cut(f,2181,2215)*2.72,1);
    }
}
