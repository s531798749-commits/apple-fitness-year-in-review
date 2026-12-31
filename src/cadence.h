// The rings have an independent clock. Cards, glyphs, fire, fracture and the medal
// keep their original frames. Every leg uses a cosine ramp, uniform travel and a soft stop.
namespace cadence {
constexpr double leg=60, pause=12;
constexpr double redIn=838, greenIn=1495, endIn=2139;
static double travel(double t,double ramp=.24) {
    t=sat(t);
    if(t>1-ramp)return 1.-travel(1.-t,ramp);
    if(t<ramp)return (t-ramp/pi*sin(pi*t/ramp))*.5/(1.-ramp);
    return (t-ramp*.5)/(1.-ramp);
}
static double step(double now,double start){return travel((now-start)/leg);}
static Pose3 scene(int i,double now,double f){
    auto regular=[&](){return getPose(i,f);};
    const bool first=now>=redIn && now<redIn+2*leg+pause;
    const bool second=now>=greenIn && now<greenIn+2*leg+pause;
    const bool closing=now>=endIn && now<=endIn+leg+24;
    if(!(first||second||closing))return regular();
    double begin=first?redIn:second?greenIn:endIn;
    const double land=begin+leg;
    const double leave=land+pause;
    const double join=step(now,begin),split=step(now,leave);
    // A wider cruise interval on the longer arc keeps its peak speed close to the straight paths.
    const double gap=first?1.-travel((now-begin)/leg,.165):1.-join;
    const double center=closing?826-68*join:826;
    Pose3 p{540,center,375.-108*i,96,1,0,0,1};
    if(now<land){
        if(first){
            if(i==0){
                // Preserve the flame and the date while the outer arrow begins its turn.
                double z=travel((now-849.)/(land-849.));
                double bow=sin(pi*z);
                p.x-=15*bow;
                p.y=mix(737.,center,z)-26*bow;
                p.tilt-=.087*bow;p.roll=.15*bow;
                p.turn=twopi*join;
                if(now<849){
                    auto before=regular();
                    before.turn+=p.turn;
                    return before;
                }
            }else{
                // Curve the pair around the date, keeping the lower rim above the unit.
                const double dir=i==1?1.:-1.;
                const double arc=sin(pi*gap);
                const double bias=arc*arc;
                p.x+=(i==1?808:764)*gap+(i==1?98:53)*bias;
                p.y+=i==1?152*arc+44*gap:-242*arc-184*gap;
                p.roll=dir*.24*gap;
                p.tilt-=.27*gap+.24*bias;
                p.turn=dir*2.1*gap;
                p.opacity=1-sm(.35,1.,gap);
            }
        }else if(second){
            if(i==1){
                if(f<1430)return regular();
                const double v=travel((now-1509.)/(land-1509.));
                double base=537-46*(1-cut(f,1410,1465));
                p.y=mix(base,center,v);
                p.tilt-=.118*sin(pi*v);p.turn=-.45*sin(pi*v);
            }else{
                const double side=i==0?-1.:1.;
                p.x+=side*804*gap;p.y+=68*gap-98*sin(pi*gap);
                p.tilt-=.28*gap;p.roll=side*.68*gap;p.turn=side*1.8*gap;
                p.opacity=1-sm(.34,1.,gap);
            }
        }else{
            if(i==2){
                if(f<2113)return regular();
                const double u=travel((now-2143.)/(land-2143.));
                p.y=mix(492.,758.,u)-29*sin(pi*u);
                p.tilt-=.08*sin(pi*u);
            }else{
                const double side=i==0?1.:-1.;
                p.y+=gap*(i==0?818:653);
                p.x+=side*86*sin(pi*gap);
                p.tilt-=(i==0?.32:.26)*gap;
                p.roll=side*.24*sin(pi*gap);p.turn=side*1.52*gap;
                p.opacity=1-sm(.35,1.,gap);
            }
        }
    }else if(!closing && now>leave){
        const double bow=sin(pi*split);
        if(first){
            double dip=54*pow(sin(pi*sat((now-leave)/30.)),2);
            if(i==1){
                p.y+=dip-289*split-98*bow;
                p.tilt-=.14*bow;
                p.turn=-.48*bow+.002*dip;
            }else{
                double side=i==0?-1.:1.;
                p.x+=side*804*split;
                p.y+=dip-124*bow+73*split;
                p.tilt-=.28*split;p.roll=side*.68*split;p.turn=side*1.8*split;
                p.opacity=1-sm(.34,1.,split);
            }
        }else{
            if(i==2){
                p.y-=334*split+106*bow;
                p.tilt-=.097*bow;
            }else{
                const double side=i==0?-1.:1.;
                p.y+=split*(i==0?848:702);
                p.tilt-=.16*split;
                p.roll=side*.64*split;p.turn=side*.88*split;
                p.opacity=1-sm(.21,.682,split);
            }
        }
        if(i==(first?1:2) && split>.7)p=p.blend(regular(),sm(.7,1.,split));
    }
    // Gentle settling without a second jump when the circles change direction.
    double release=closing?18:pause;
    double expand=sm(land-10,land,now)*(1-sm(land,land+release,now));
    double factor=1+(closing?.019:.010)*expand;
    p.r*=factor;p.w*=factor;
    return p;
}
}
