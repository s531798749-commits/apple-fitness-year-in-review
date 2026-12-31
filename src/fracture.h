static CGPoint polar(double theta,double l){return {l*cos(theta),l*sin(theta)};}
struct Edge{CGPoint p[10];};
static void fissure(initializer_list<CGPoint> nodes,double k,double weight){
    if(k<.001)return;
    const CGPoint* it=nodes.begin();
    int n=nodes.size()-1;
    for(int i=0;i<n;i++){
        double a=sat(k*n-i);
        if(a<=0)break;
        auto p=it[i],q=it[i+1];q.x=mix(p.x,q.x,a);q.y=mix(p.y,q.y,a);
        double w=weight*(1.-i*.88/n)*(.32+.68*k);
        line(p.x+1,p.y+2,q.x+1,q.y+2,w+1.3,0xe3ff78,.75);
        line(p.x,p.y,q.x,q.y,w,0x0a1502);
    }
}
static void fracture(double f,Pose3 pose){
    if(f<1093||f>=1430)return;
    double t=(f-1093)/60.,restore=1-cut(f,1392,1430);
    double front=sm(1092,1098,f)*restore;
    double pull=sm(1095,1109,f)*restore;
    double freeFall=sm(1096,1128,f)*restore;
    double shake=sin(1.55*(f-1093))*exp(-max(0.,t)*9)*5.7*front;
    double R=pose.r,inner=R-pose.w/2,outer=R+pose.w/2;
    const double degrees[4]={-48,-40,-30,-4};
    const double jag[4][10]={{-12,3,-6,13,10,22,2,5,-6,-14},
      {-16,2,-6,6,1,14,5,16,12,19},
      {8,4,-3,2,17,11,18,2,5,-6},
      {-9,6,24,15,28,14,-2,5,-6,-15}};
    Edge E[4];
    for(int i=0;i<4;i++)for(int j=0;j<10;j++){
        double r=mix(inner-1,outer+1,j/9.);
        E[i].p[j]=polar(degrees[i]*pi/180.+jag[i][j]/R,r);
    }
    auto raw=CGBitmapContextCreateImage(g);
    double z=CGImageGetWidth(raw)/1080.;
    auto im=CGImageCreateWithImageInRect(raw,CGRectMake(206*z,floor((pose.y-335)*z),668*z,670*z));
    CGImageRelease(raw);
    fill(0);CGContextFillRect(g,CGRectMake(0,0,1080,1920));
    push();move(pose.x-shake,pose.y+shake*.54);
    // One crack travels through the upper-right rim. The ledge breaks free after its fault line opens.
    for(int i:{3,2,1,0}){
        int next=(i+1)%4;
        double dx=0,dy=0,a=0,vis=1;
        double age=max(0.,t);
        double collapse=0;
        if(i!=3){
            double delay=i==1?.22:i==0?.55:.40;
            collapse=max(0.,age-delay);
            vis=1-sm(.47,.94,collapse);
            if(vis<.0001)continue;
        }
        double osc=sin(age*7.2)*exp(-age*3.5);
        if(i==0){
            dx=17*pull+29*freeFall;dy=-20*pull-14*freeFall;a=-.31*pull-.14*freeFall;
        }
        if(i==1){
            dx=48*pull+49*freeFall;dy=-18*pull+61*freeFall;
            a=(.28*pull+.3*freeFall+.18*osc)*restore;
        }
        if(i==2){
            dx=31*pull+28*freeFall;dy=2*pull+45*freeFall;
            a=(.08*pull-.31*freeFall-.16*osc)*restore;
        }
        if(i!=3){
            dx+=(i==1?172:i==2?136:72)*collapse;
            dy+=(i==0?740:i==1?598:488)*collapse*collapse;
            a+=(i==2?.91:-1.7)*collapse;
        }
        push();move(dx,dy);
        auto pivot=polar(degrees[i]*pi/180.,R);
        move(pivot.x,pivot.y);rot(a);move(-pivot.x,-pivot.y);
        auto l=E[i].p,r=E[next].p;
        double s=atan2(l[9].y,l[9].x),e=atan2(r[9].y,r[9].x);
        CGContextBeginPath(g);CGContextMoveToPoint(g,l[0].x,l[0].y);
        for(int j=1;j<=9;j++)CGContextAddLineToPoint(g,l[j].x,l[j].y);
        CGContextAddArc(g,0,0,outer+1,s,e,0);
        for(int j=9;j>=0;j--)CGContextAddLineToPoint(g,r[j].x,r[j].y);
        CGContextAddArc(g,0,0,inner-1,atan2(r[0].y,r[0].x),atan2(l[0].y,l[0].x),1);
        CGContextClosePath(g);push();CGContextClip(g);
        push();alph(vis);CGContextScaleCTM(g,1,-1);
        CGContextDrawImage(g,CGRectMake(-334,pose.y-floor((pose.y-335)*z)/z-670,668,670),im);
        pop();
        if(i==3){
            fissure({r[5],{173,-205},{145,-205},{139,-223},{116,-222},{125,-234},{103,-253},{81,-253},{68,-271}},front,6);
            fissure({{139,-223},{150,-239},{141,-242},{145,-268},{155,-278}},sm(1095,1103,f)*restore,3.8);
            fissure({{116,-222},{114,-207},{99,-210},{87,-191}},sm(1095,1106,f)*restore,3.5);
            fissure({l[4],{262,35},{280,48},{254,65},{260,85},{238,96},{248,112},{234,139},{231,155}},sm(1095,1116,f)*restore,5.8);
            fissure({{254,65},{238,58},{232,67},{210,66}},sm(1104,1112,f)*restore,3.4);
        }else if(i==2){
            fissure({l[4],{243,-110},{244,-94},{268,-95},{274,-79},{293,-81}},pull,3.5);
        }
        pop();
        if(i==3||vis>0)for(int j=1;j<10;j++){
            auto facetEdge=[&](CGPoint p,CGPoint q,int side){
                double amount=(side==0?pull:freeFall)*vis;
                double shift=amount*(6+5*seed01(i*11+j));
                if(i==3&&side==1)shift=13*pull;
                double vx=side==0?-shift:shift*.64,vy=side==0?-shift*.4:shift;
                facet({p,q,{q.x+vx,q.y+vy},{p.x+vx,p.y+vy}},side==0?(j%2?0x507603:0x2a5400):(j%2?0x8fb811:0x436000),amount);
                line(p.x,p.y,q.x,q.y,1.8,0xdeff88,amount*.85);
            };
            facetEdge(l[j-1],l[j],0);facetEdge(r[j-1],r[j],1);
        }
        pop();
    }
    // Close from the two exposed rock faces on the return beat.
    if(f>1392){
        double close=cut(f,1392,1427);
        if(close>.01){
            push();
            double mid=-26*pi/180.;
            CGContextBeginPath(g);CGContextMoveToPoint(g,0,0);
            CGContextAddArc(g,0,0,outer+25,mid-.66,mid+.66,0);CGContextClosePath(g);
            CGContextClip(g);
            push();alph(close);CGContextScaleCTM(g,1,-1);
            CGContextDrawImage(g,CGRectMake(-334,pose.y-floor((pose.y-335)*z)/z-670,668,670),im);pop();
            pop();
        }
    }
    CGImageRelease(im);
    CGPoint focal=E[0].p[5];
    double spall=sm(1092,1093,f)*(1-sm(1099,1107,f));
    if(spall>0){
        glow(focal.x,focal.y,65,lime,.57*spall);
        for(int j=0;j<9;j++){
            auto end=E[0].p[j+1],start=E[0].p[j];
            double v=sm(1092+j*.50,1093+j*.50,f);
            line(start.x,start.y,end.x,end.y,6,0x101900,v*spall);
        }
    }
    // Smaller chips fall in delayed streaks from the original break.
    for(int j=0;j<59;j++){
        double q=seed01(j+418),v=seed01(j+845),t0=seed01(j+609);
        double dt=t-.23*t0;
        if(j<16)dt-=.42;
        if(j<9)dt-=.52;
        if(j<4)dt-=1.05;
        if(dt<=0)continue;
        double k=restore*(1-sm(.44,.94,dt));
        if(k<.005)continue;
        double x,y;
        {
            x=focal.x+12*q+dt*(70+356*q);y=focal.y+57*t0+dt*(-265+438*v)+545*dt*dt;
            if(j<9){x=282+dt*(50+q*90);y=-17+dt*(-98+128*v)+523*dt*dt;}
        }
        k*=sm(530,440,x)*sm(327,210,y);
        if(k<.001)continue;
        push();move(x,y);rot(17*j+dt*6.75);
        scale((2+12*q*q)*k);
        facet({{-1.15,.14},{-.42,-.81},{.89,-.28},{.17,.47}},0xaff908,.93);
        facet({{.89,-.28},{.17,.47},{-.42,.71},{-.88,.25}},0x568507,.92);
        pop();
    }
    pop();
}
