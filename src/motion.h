// Joint positions are expressed in local artwork coordinates, +y down.
namespace figures {
using P=CGPoint;
static P blend(P a,P b,double u){return {mix(a.x,b.x,u),mix(a.y,b.y,u)};}
static P joint(P a,double deg,double length){
    return {a.x+length*sin(deg*pi/180),a.y+length*cos(deg*pi/180)};
}
static C tint(C a,C b,double k){
    k=sat(k); return (unsigned)round(255*mix(r(a),r(b),k))<<16 |
        (unsigned)round(255*mix(gr(a),gr(b),k))<<8 | (unsigned)round(255*mix(::b(a),::b(b),k));
}
static void strokePiece(P a,P b,double sz,C c){
    line(a.x,a.y,b.x,b.y,sz,c);
}
static void tapered(P a,P b,double start,double end,C c){
    auto x=b.x-a.x,y=b.y-a.y;double l=hypot(x,y);
    if(l<.01)return;
    double h=y/l*.5,k=-x/l*.5;
    CGContextBeginPath(g);
    CGContextMoveToPoint(g,a.x+h*start,a.y+k*start);
    CGContextAddLineToPoint(g,b.x+h*end,b.y+k*end);
    CGContextAddLineToPoint(g,b.x-h*end,b.y-k*end);
    CGContextAddLineToPoint(g,a.x-h*start,a.y-k*start);CGContextClosePath(g);
    fill(c);CGContextFillPath(g);
    disk(a.x,a.y,start*.5,c);disk(b.x,b.y,end*.5,c);
}
// Two-link leg solver. The ankle trajectory defines the stance, not the knee rotation.
static P knee(P hip,P ankle){
    double dx=ankle.x-hip.x,dy=ankle.y-hip.y;
    double len=hypot(dx,dy),r=min(len,109.96);
    double along=(r*r+56*56-54*54)/(2*r);
    double bend=sqrt(max(0.,56*56-along*along));
    return {hip.x+along*dx/len+bend*dy/len,hip.y+along*dy/len-bend*dx/len};
}
static double cycle(double phase,const array<double,12>& v){
    double p=(phase-floor(phase))*12;
    int i=floor(p);double s=p-i;
    double a=v[(i+11)%12],b=v[i],c=v[(i+1)%12],d=v[(i+2)%12];
    return b+s*.5*(c-a+s*(2*a-5*b+4*c-d+s*(3*b-3*c+d-a)));
}
struct Limb {P root,knee,ankle,toe,shoulder,elbow,hand;};
struct Body {P head,chest,hip;Limb limb[2];};
static Body motionCycle(double phase,double run){
    Body p;
    // Double support in walking, single support and an airborne interval in running.
    double yw=cycle(phase,{17,18,14,9,9,12,17,18,14,9,9,12});
    double yr=cycle(phase,{15,24,25,17,5,3,15,24,25,17,5,3});
    double y=mix(yw,yr,run);
    double roll=sin(phase*twopi-.43),turn=cos(phase*twopi-.25);
    double pitch=5.4+run*12+1.7*sin(phase*twopi*2-.4);
    p.hip={-5-run*4+1.6*sin(phase*twopi*2),y};
    p.chest=joint(p.hip,180-pitch,61);
    p.head=joint(p.chest,180-10-6*run-1.4*cos(phase*twopi*2),46);
    p.head.y+=.15*(15-y);
    for(int j=0;j<2;j++){
        double q=phase+.5*j,side=j?1:-1;
        Limb& s=p.limb[j];
        s.root={p.hip.x-side*(3.4*turn-2),p.hip.y+1.7*side*roll};
        double xw=cycle(q,{42,29,16,3,-10,-23,-36,-47,-45,-21,11,36});
        double zw=cycle(q,{115,115,115,115,115,115,114,107,95,92,101,109});
        // Planted walk, then a running stride whose shank trails the thigh in flight.
        // Solving the folded recovery leg from the foot would make the knee snap.
        P ankleW={p.hip.x+xw,zw};
        P kneeW=knee({s.root.x,yw+1.7*side*roll},ankleW);
        double thigh=cycle(q,{37,40,26,0,-20,-31,-30,-8,24,51,61,50});
        double shin=cycle(q,{1,-27,-42,-42,-51,-77,-104,-122,-114,-84,-43,-11});
        P kneeR=joint(s.root,thigh,56);
        P ankleR=joint(kneeR,shin,54);
        s.ankle=blend(ankleW,ankleR,run);
        s.knee=blend(kneeW,kneeR,run);
        double footW=cycle(q,{-12,7,8,8,8,8,14,43,66,35,7,-20});
        double footR=cycle(q,{0,7,8,20,57,88,108,111,88,52,17,-7});
        s.toe=joint(s.ankle,90-mix(footW,footR,run),14+3*run);
        double swing=cos(twopi*(q-.018));
        double shoulder=sin(twopi*(q+.19));
        s.shoulder={p.chest.x-(5+4*run)*shoulder+side*2,p.chest.y-side*2*roll};
        double arm=mix(-6-32*swing,-17-55*swing,run);
        double flex=mix(27-6*cos(twopi*(q-.082)),88-8*cos(twopi*(q-.069)),run);
        s.elbow=joint(s.shoulder,arm,43.5);
        s.hand=joint(s.elbow,arm+flex,43);
    }
    return p;
}
// Short symmetric sampling keeps the cadence and contact timing while softening
// the peaks in foot acceleration as a stride reverses direction.
static Body gait(double phase,double pace,double rate){
    auto p=motionCycle(phase,pace);
    for(int offset:{-1,1,-2,2}){
        auto q=motionCycle(phase+rate*offset,pace);
        double weight=(abs(offset)==1?4.:1.)/16.;
        auto accum=[weight](P& a,P b){a.x+=weight*b.x;a.y+=weight*b.y;};
        auto sum=[&](P& a,P b){
            if(offset==-1){a.x*=.375;a.y*=.375;}
            accum(a,b);
        };
        sum(p.hip,q.hip);sum(p.chest,q.chest);sum(p.head,q.head);
        for(int i=0;i<2;i++){
            auto &u=p.limb[i],&v=q.limb[i];
            sum(u.root,v.root);sum(u.knee,v.knee);sum(u.ankle,v.ankle);sum(u.toe,v.toe);
            sum(u.shoulder,v.shoulder);sum(u.elbow,v.elbow);sum(u.hand,v.hand);
        }
    }
    return p;
}
static void renderBody(const Body& p,bool green,double front,double thick,double fade){
    C body=green?0xb7ff17:0x67f9ff;
    C leg=green?0x99f308:0x31e3f8;
    C far=green?0x6abd06:0x0a91b8;
    double T=thick;
    push();alph(fade);CGContextBeginTransparencyLayer(g,NULL);
    auto drawLeg=[&](int i,C c){
        auto &a=p.limb[i];
        tapered(a.root,a.knee,24*T,20*T,c);
        tapered(a.knee,a.ankle,20*T,17*T,c);
        tapered(a.ankle,a.toe,16*T,12.4*T,c);
    };
    auto drawArm=[&](int i,C c){
        auto &a=p.limb[i];
        tapered(a.shoulder,a.elbow,20*T,17.9*T,c);
        tapered(a.elbow,a.hand,18*T,15.8*T,c);
    };
    drawLeg(0,tint(far,leg,front));drawArm(0,tint(far,body,front));
    drawLeg(1,leg);
    tapered(p.chest,p.hip,(34+10*front)*T,(29+9*front)*T,body);
    strokePiece(p.limb[0].shoulder,p.limb[1].shoulder,17.5*T,body);
    drawArm(1,body);
    disk(p.head.x,p.head.y,19.75*T,green?0xcaff43:0x9affff);
    CGContextEndTransparencyLayer(g);pop();
}
// Turn in two steps. The trailing shoe plants first; shoulders lead the hips.
static Body walkToStance(double f){
    double settle=range(f,929,947);
    double clock=min(f,929.)+18*(settle-pow(settle,3)+.5*pow(settle,4));
    double phase=(clock-938.)/64.+1.50;
    Body p=gait(phase,0,(1-sm(929,947,f))/64.);
    double head=cut(f,933,963),chest=cut(f,938,974),pelvis=cut(f,943,981);
    double shift=sin(pi*sm(940,980,f));
    double sway=9*sin(twopi*range(f,940,980))*shift;
    double hx=-14*(1-pelvis)+sway;
    double off=-57+43*cut(f,838,942);
    p.hip.x+=off;p.chest.x+=off;p.head.x+=off;
    p.hip=blend(p.hip,{hx,13.0-4*shift},pelvis);
    p.chest=blend(p.chest,{hx*.65,-48-3*shift},chest);
    p.head=blend(p.head,{hx*.6+2*shift,-94-3*shift},head);
    for(int i=0;i<2;i++){
        Limb& s=p.limb[i];double side=i?1:-1;
        for(P* point:{&s.root,&s.knee,&s.ankle,&s.toe,&s.shoulder,&s.elbow,&s.hand})point->x+=off;
        double plant= i?sm(956,980,f):sm(940,959,f);
        double up=sin(pi*plant);
        s.root=blend(s.root,{p.hip.x+side*12,p.hip.y},pelvis);
        s.ankle=blend(s.ankle,{side*43,115},plant);
        s.ankle.y-=11*up;
        s.toe=blend(s.toe,{side*50,117},plant);
        s.toe.y-=12*up;
        double kneeTurn=sm(940,979,f);
        s.knee=blend(s.knee,{side*(29+4*up)+hx*.5,64-7*up},kneeTurn);
        // Let the swinging arms open into the turn instead of crossing the torso.
        double lower=sm(939,980,f);
        s.shoulder=blend(s.shoulder,{p.chest.x-side*20,p.chest.y},chest);
        s.elbow=blend(s.elbow,{hx-side*(39+12*shift),p.chest.y+36},sm(939,978,f));
        s.hand=blend(s.hand,{hx-side*(43+12*shift),p.chest.y+77-5*shift},lower);
    }
    return p;
}
// A staged clean and press, with a fixed floor and a small catch at the shoulders.
static Body cleanAndPress(double f,double& x,double& y,double& angle,double& thrust){
    double reach=cut(f,980,1010);
    double pick=cut(f,1016,1041);
    double rack=cut(f,1036,1057);
    double catchBar=sin(pi*sm(1045,1069,f));
    double dip=sm(1062,1079,f)*(1-cut(f,1079,1093));
    double force=range(f,1076,1093);
    thrust=force*force*(1.65-.65*force);
    double relax=cut(f,1094,1106);
    double low=reach*(1-pick);
    Body p;
    p.hip={0,13+45*low+11*catchBar+25*dip-2*thrust+8*relax};
    p.chest={0,p.hip.y-61+23*low+3*dip};
    p.head={0,p.chest.y-46+4*low};
    double grip=cut(f,982,1009);
    y=84.-60*pick;
    y=mix(y,p.chest.y-5,rack);
    y=mix(y,-133.8,thrust)+10*relax;
    x=12*thrust-3*relax; angle=-.013*thrust+.013*relax;
    for(int i=0;i<2;i++){
        double a=i?1:-1;
        auto& l=p.limb[i];
        l.root={12*a,p.hip.y};
        l.knee={a*(29+31*low+7*catchBar+18*dip+5*thrust),(p.hip.y+115)/2+8*low};
        l.ankle={43*a,115};l.toe={50*a,117};
        auto& arm=p.limb[1-i];
        arm.shoulder={a*(20+3*low),p.chest.y};
        arm.hand=blend({a*43,p.chest.y+77},{x+a*(56+12*thrust),y+a*68*angle},grip);
        // The hands follow the bar throughout. Elbows turn under it during the clean.
        double turnUnder=sin(pi*rack);
        double spread=39+4*grip+7*low+23*rack+14*turnUnder;
        double elbowY=p.chest.y+36-25*turnUnder;
        P elbow={a*spread,elbowY};
        double straighten=sm(0,1,thrust);
        arm.elbow=blend(elbow,{(arm.shoulder.x+arm.hand.x)*.5+a*(2+4*relax),(arm.hand.y+arm.shoulder.y)*.5+4*relax},straighten);
    }
    return p;
}
static void bar(double y,double x,double ang,double alpha,double thrust,double grip){
    if(alpha<=0)return;
    push();move(x,y);rot(ang);alph(alpha);
    CGContextBeginTransparencyLayer(g,NULL);
    double grow=.76+.24*cut(alpha,0,1);
    CGContextScaleCTM(g,grow,grow);
    for(int s:{-1,1}){
        double px=s*121;
        line(px,-29,px,29,20,0xabfb0e);
        line(s*143,-18,s*143,18,12,0x88d705);
    }
    line(-154,0,154,0,10,0xc6ff54);
    for(int s:{-1,1}){
        line(121*s,-29,121*s,29,20,0xb6ff14);
        line(143*s,-18,143*s,18,12,0x91eb04);
        line(121*s-3,-27,121*s-3,15,3,0xf1ffb6,.53);
        double h=s*(56+12*thrust);
        line(h-3,-1,h+3,-1,15,0xdfff80,grip);
    }
    CGContextEndTransparencyLayer(g);pop();
}
static void strength(double f){
    if(f<841||f>=1131)return;
    double x=0,y=84,angle=0,thrust=0;
    Body p=f<980?walkToStance(f):cleanAndPress(f,x,y,angle,thrust);
    double zoom=.85+.15*cut(f,948,1075);
    double ground=612+2*cut(f,966,1060);
    push();move(540,ground-123*zoom);scale(zoom);
    double opacity=held(f,841,1131,22,19);
    alph(opacity);CGContextBeginTransparencyLayer(g,NULL);
    renderBody(p,true,cut(f,938,980),1.,1.);
    double show=sm(968,992,f);
    if(show>.001){
        push();move(x,y);rot(angle);
        line(-51,0,51,0,19,0,show);
        pop();
        bar(y,x,angle,show,thrust,sm(1003,1009,f));
        if(fabs(y-p.head.y)<32){
            disk(p.head.x,p.head.y,25,0);
            disk(p.head.x,p.head.y,19.75,0xcaff43);
        }
    }
    CGContextEndTransparencyLayer(g);pop();
    // Contact is tied to the right plate, not to a timer before the lift.
    double impulse=held(f,1092,1109,1,15);
    if(impulse>0){
        double X=677,Y=321;
        glow(X,Y,76,lime,impulse*.86);
        disk(X,Y,6,0xf7ffbf,impulse);
        for(int j=0;j<7;j++){
            double a=-1.42+j*.33;
            double l=8+(f-1093)*4.1;
            line(X+l*cos(a),Y+l*sin(a),X+(l+17+6*(j%3))*cos(a),Y+(l+17+6*(j%3))*sin(a),2.6,0xe8ff91,impulse*.9);
        }
    }
}
static Body startRunning(double f,double pace){
    double t=max(0.,f-1756),a=sat(t/90);
    double phase=.25+t/68+(1./43.-1./68.)*(90*(a*a*a-.5*a*a*a*a)+max(0.,t-90));
    Body p=gait(phase,pace,mix(1./68.,1./43.,sm(0,90,t)));
    if(f>=1819)return p;
    double turn=cut(f,1755,1805),waist=cut(f,1760,1811);
    double anticipation=sin(pi*range(f,1749,1794));
    double breath=sin((f-1574)*twopi/142.)*1.35;
    p.head=blend({6*anticipation,-94+breath+5*anticipation},p.head,cut(f,1751,1801));
    p.chest=blend({3*anticipation,-47+breath+5*anticipation},p.chest,turn);
    p.hip=blend({0,14+4*anticipation},p.hip,waist);
    for(int i=0;i<2;i++){
        double dir=i?1:-1;
        double feet=i?sm(1765,1816,f):sm(1762,1802,f);
        auto& s=p.limb[i];
        s.root=blend({12*dir,14+4*anticipation},s.root,waist);
        s.knee=blend({15*dir+3*anticipation,64},s.knee,waist);
        s.ankle=blend({16*dir,115},s.ankle,feet);
        s.toe=blend({20*dir,117},s.toe,feet);
        s.shoulder=blend({-dir*18,-46+breath},s.shoulder,turn);
        s.elbow=blend({-dir*39,-15+breath},s.elbow,turn);
        s.hand=blend({-dir*40,26+breath},s.hand,cut(f,1756,1809));
    }
    return p;
}
static void marathon(double f){
    if(f<=1567||f>=2113)return;
    double m=medal(f),running=cut(f,1771,1848);
    auto p=startRunning(f,running);
    push();move(540,492+156*m-6+7*running);
    scale(.63+.159*m);
    renderBody(p,false,1-cut(f,1758,1808),1.055,held(f,1567,2113,24,25));
    pop();
}
}
