'use strict'
// All coordinates refer to the 1080 x 1920 design grid. The plate contains no text.
const FitnessCopy=(r,lang)=>{
  const en=lang==='en', L=(zh,eng)=>en?eng:zh
  const months='Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec'.split(' ')
  const date=i=>new Date(Date.UTC(r.year,0,i+1))
  const md=i=>{const d=date(i),m=d.getUTCMonth(),n=d.getUTCDate();return L((m+1)+' 月 '+n+' 日',months[m]+' '+n)}
  const pad=x=>String(x).padStart(2,'0'), end=date(r.days.length-1)
  const range=L('01.01   —   '+pad(end.getUTCMonth()+1)+'.'+pad(end.getUTCDate()),'Jan 1   —   '+md(r.days.length-1))
  const time=m=>Math.floor(m/60)+L(' 小时 ',' hr ')+(m%60)+L(' 分钟',' min')
  const labels=L(['传统力量训练','爬坡','爬楼','骑行'],['Strength Training','Walks & Runs','Stair Climbing','Cycling'])
  const sessions=L('次',r.sessions===1?'workout':'workouts')
  const days=L('全年运动 '+r.active+' 天',r.active+(r.active===1?' active day':' active days'))
  const title=L('苹果健身年度报告','Apple Fitness Year in Review')
  const delta=(z,fat)=>z.delta===0?L('持平','No change'):(z.delta>0?'+':'−')+Math.abs(z.delta).toFixed(1)+' '+(fat?L('个百分点','percentage points'):L('公斤','kg'))
  return {en,L,months,md,range,time,labels,sessions,days,title,delta}
}
function FitnessSummary(r,lang){
  const {L,md,range,time,labels,sessions,days,title,delta}=FitnessCopy(r,lang)
  const lines=[title+' · '+r.year,range,'']
  for(const [i,z] of [r.weight,r.fat].entries()){
    if(!z)continue
    const value=n=>n.toFixed(1)+(i?'%':' kg')
    lines.push(L(i?'体脂率':'体重',i?'Body Fat':'Weight')+'  '+(z.count>1?
      md(z.begin)+' '+value(z.initial)+'  →  '+md(z.end)+' '+value(z.final)+'  ('+delta(z,i)+')':
      md(z.end)+' '+value(z.final)))
  }
  if(r.kcal!=null)lines.push(L('活动消耗','Active calories')+'  '+r.kcal+' kcal   '+L('最高日','Peak')+' '+md(r.peakIndex)+' '+r.peak+' kcal')
  lines.push('',r.sessions+' '+sessions+' · '+time(r.minutes)+' · '+days)
  r.counts.forEach((v,i)=>lines.push(labels[i]+'  '+v+'×  '+time(r.durations[i])))
  if(r.steps!=null)lines.push(L('估算步数','Estimated steps')+'  '+r.steps.toLocaleString('en-US'))
  if(r.km!=null)lines.push(L('步行与跑步','Walking & running')+'  '+r.km+' km  ≈ '+r.marathons.toFixed(1)+L(' 个全马',' marathons'))
  if(r.missing)lines.push(L('缺少摘要的天数（仅补充可用活动能量）','Days missing summaries (available energy samples used)')+'  '+r.missing)
  if(r.excluded)lines.push(L('已排除组外训练','Excluded workouts')+'  '+r.excluded)
  if(r.ignored)lines.push(L('跳过的无效记录','Invalid records skipped')+'  '+r.ignored)
  return lines.join('\n')
}
function FitnessDraw(c,r,lang,f){
  const {en,L,months,md,range,time,labels,sessions,days,title,delta}=FitnessCopy(r,lang)
  const white='#f5f5f7',gray='#aaaab1',red='#ff2868',green='#b2ff10',blue='#35eafa'
  const norm=(s,e,n=f)=>Math.min(1,Math.max(0,(n-s)/(e-s)))
  const smooth=(s,e,n)=>{const x=norm(s,e,n);return x*x*(3-2*x)}
  const ease=(s,e)=>{const x=norm(s,e);return x*x*x*(10+x*(-15+6*x))}
  const held=(s,e,a=20,b=16)=>smooth(s,s+a)*(1-smooth(e-b,e))
  const fmt=n=>Math.round(n).toLocaleString('en-US')
  const font=(size,weight=650)=>weight+' '+size+'px "Segoe UI Variable","Segoe UI","Arial","Microsoft YaHei","PingFang SC",sans-serif'
  function text(s,x,y,size,col=white,alpha=1,weight=650,align='center',max=968){
    if(alpha<=0)return
    c.save();c.globalAlpha=alpha;c.fillStyle=col;c.font=font(size,weight);c.textAlign=align
    const m=c.measureText(s)
    c.fillText(s,x,y+(m.actualBoundingBoxAscent-m.actualBoundingBoxDescent)/2+20*(1-alpha),max)
    c.restore()
  }
  function line(x,y,X,Y,w,col,a=1){
    c.save();c.globalAlpha=a;c.lineWidth=w;c.strokeStyle=col;c.lineCap='round'
    c.beginPath();c.moveTo(x,y);c.lineTo(X,Y);c.stroke();c.restore()
  }
  function dot(x,y,radius,col,a){
    c.save();c.globalAlpha=a;c.beginPath();c.arc(x,y,radius,0,Math.PI*2);c.fillStyle=col;c.fill();c.restore()
  }
  function number(value,unit,y,size,u,color,a,s,e,decimal=false){
    if(a<=0)return
    const show=n=>decimal?n.toFixed(1):fmt(n)
    const n=show(value*(s?ease(s,e):1))
    c.font=font(size,760)
    const width=c.measureText(n).width, endWidth=c.measureText(show(value)).width
    c.font=font(u,650)
    const suffix=unit?c.measureText(unit).width+24:0
    c.save();c.translate(540,y);const k=Math.min(1,948/(endWidth+suffix));c.scale(k,k)
    text(n,-suffix/2,0,size,white,a,760,'center',1500)
    if(unit)text(unit,(width-suffix)/2+24,size*.33-u*.36,u,color,a,650,'left')
    c.restore()
  }
  function bars(steps,start,stop){
    const a=held(start,stop,28,20),col=steps?blue:red,y=steps?1510:1572
    const values=r.months.map(m=>steps?m.steps:m.kcal),max=Math.max(...values)
    if(a<=0||!max)return
    values.forEach((v,i)=>{
      const x=144+i*72,h=146*v/max*(1-(1-norm(0,steps?49:31,f-start-i*(steps?2.7:1.44)))**4)
      if(h>1)line(x,y,x,y-h,34,col,a*.94)
      text(en?months[i]:String(i+1),x,y+67,en?25:30,gray,a)
    })
    text(steps?L('每月步数','Steps by month'):L('每月活动消耗','Active calories by month'),540,y+135,34,gray,a)
  }
  function body(z,fat,y,delay){
    if(!z)return
    const a=held(191+delay,430,21),col=fat?'#42dcff':'#adf918'
    const format=v=>v.toFixed(1)+(fat?'%':'')
    text(fat?L('体脂率','Body Fat'):L('体重','Weight'),123,y,57,col,a,720,'left')
    if(z.count===1){
      text(md(z.end),957,y,42,gray,a,550,'right')
      text(format(z.final)+(fat?'':' kg'),540,y+181,118,white,a)
      text(L('仅一天有记录','One day recorded'),540,y+351,41,gray,a);return
    }
    const finish=a*smooth(198+delay,217+delay)
    text(delta(z,fat),957,y,en&&fat?39:48,col,finish,650,'right',510)
    text(format(z.initial),291,y+138,fat?119:136,'#b2b2bc',a,750,'center',360)
    text(format(z.final),789,y+138,fat?119:136,white,finish,750,'center',360)
    text('→',540,y+138,86,'#83838a',finish)
    text(md(z.begin),124,y+505,35,gray,a,600,'left')
    text(md(z.end),956,y+505,35,gray,a,600,'right')
    const p=z.points,values=p.map(v=>v[1]),low=Math.min(...values),high=Math.max(...values)
    const base=y+448, last=z.end-z.begin
    const x=t=>128+t*824/last, Y=v=>base-125-159*(v-(low+high)/2)/Math.max(1,high-low)
    const cursor=last*smooth(203+delay,331+delay)
    if(!cursor)return
    line(128,base,952,base,2,'#343439',a)
    for(let i=1;i<=3;i++)line(128+206*i,base,128+206*i,base-209,1.7,'#26262a',a*.67)
    function tangent(i){
      if(i===0||i===p.length-1)return 0
      const slope=j=>(p[j][1]-p[j-1][1])/(p[j][0]-p[j-1][0])
      const left=slope(i),right=slope(i+1)
      return left*right>0?2*left*right/(left+right):0
    }
    c.save();c.beginPath();c.moveTo(128,Y(p[0][1]))
    let cy=0
    for(let i=1;i<p.length&&p[i-1][0]<cursor;i++){
      const [t,v]=p[i-1],[end,w]=p[i],dt=end-t,stop=Math.min(end,cursor)
      const m0=dt*tangent(i-1),m1=dt*tangent(i)
      const n=Math.ceil((x(stop)-x(t))/2)
      for(let j=1;j<=n;j++){
        const d=t+(stop-t)*j/n,u=(d-t)/dt
        cy=Y(v+(w-v)*smooth(0,1,u)+u*(1-u)*((1-u)*m0-u*m1))
        c.lineTo(x(d),cy)
      }
    }
    c.globalAlpha=a;c.strokeStyle=col;c.lineWidth=8;c.lineJoin='round';c.stroke()
    c.lineTo(x(cursor),base);c.lineTo(128,base)
    const shade=c.createLinearGradient(0,base-211,0,base);shade.addColorStop(0,col+'50');shade.addColorStop(1,col+'00')
    c.fillStyle=shade;c.fill();c.shadowColor=col;c.shadowBlur=24
    dot(x(cursor),cy,15,col,a);dot(x(cursor),cy,9,white,a);c.restore()
    dot(128,Y(p[0][1]),11,col,a);dot(128,Y(p[0][1]),5,'black',a)
  }
  const has=!!(r.weight||r.fat),both=r.weight&&r.fat
  if(f<300){
    const appear=has?30:40,stop=has?187:286
    text(String(r.year),540,1304,199,white,held(appear,stop,30,23),780)
    text(title,540,1485,en?58:68,white,held(appear+12,stop+2,30,23))
    text(range,540,1614,36,gray,held(appear+24,stop+4,30,23))
  }
  if(has&&f>=191&&f<430){
    text(L('身体变化','Body Trends'),en?650:608,240,en?61:79,white,held(205,416))
    body(r.weight,false,both?461:746,0);body(r.fat,true,both?1123:746,both?5:0)
  }
  if(f>=300&&f<664){
    const start=has?430:308,a=held(start,664,24,18),b=held(has?454:344,664,24,18)
    text(L('全年累计消耗','Active calories this year'),540,205,49,white,b)
    text(L('活动','Move'),540,871,59,white,b)
    if(r.kcal!=null)number(r.kcal,L('千卡','kcal'),1287,156,49,red,a,start,has?476:422)
    else text(L('暂无活动数据','No active energy data'),540,1287,60,gray,a)
    bars(false,has?434:316,664)
  }
  if(f>=669&&f<883){
    const a=held(669,883)
    text(L('活动消耗最高的一天','Most active calories in a day'),540,180,53,white,a)
    text(r.peak==null?L('暂无记录','No data'):md(r.peakIndex),540,756,94,white,a)
    text(String(r.year),540,891,45,gray,a)
    if(r.peak!=null){
      number(r.peak,L('千卡','kcal'),1287,172,54,red,a)
      const m=new Date(Date.UTC(r.year,0,1+r.peakIndex)).getUTCMonth(),list=r.months[m].days
      list.forEach((d,i)=>{
        const x=134+812*i/Math.max(1,list.length-1),isPeak=d===r.peakIndex
        const h=150*r.energy[d]/(r.energy[r.peakIndex]||1)*(1-(1-norm(0,43,f-669-i*1.14))**4)
        if(h)line(x,1582,x,1582-h,14,red,isPeak?a:a*.4)
        if(isPeak)dot(x,1559-h,7,white,a)
        if(isPeak||([0,14,list.length-1].includes(i)&&Math.abs(d-r.peakIndex)>=2))
          text(String(i+1),x,1641,31,isPeak?white:gray,a)
      })
      text(L((m+1)+' 月每日活动消耗','Daily active calories · '+months[m]),540,1709,34,gray,a)
    }
  }
  if(f>=944&&f<1166){
    const a=held(944,1164,22,18),b=held(948,1166)
    text(L('锻炼','Exercise'),540,666,54,white,held(944,1086))
    number(r.sessions,sessions,983,en?185:204,en?48:56,green,a,946,1040)
    text(time(r.minutes),540,1153,58,white,a)
    r.months.forEach((month,i)=>{
      const y=1276+i*28
      text(String(i+1).padStart(2,'0'),132,y,23,gray,b)
      month.days.forEach((d,j)=>{
        const x=184+j*25.5,p=smooth(d,d+20,ease(948,1053)*(r.days.length+20))
        dot(x,y,5.4,'#292931',b)
        if(r.days[d]){
          dot(x,y,7.2+Math.sin(p*Math.PI)*4,green,p*b)
          if(r.days[d]>1)dot(x,y,3.5,'black',p*b)
        }
      })
    })
    text(days,540,1684,45,white,held(1017,1161))
  }
  if(f>=1187&&f<1508){
    const a=held(1232,1508,14,18)
    text(String(r.sessions),540,450,137,white,a,760,'center',342)
    text(L('次锻炼',sessions),540,580,43,green,a)
    text(time(r.minutes),540,894,53,white,held(1189,1508))
    const icons=['M-33 -17H33 M-27 -29V-5 M27 -29V-5 M-16 -17L0 10L16 -17 M0 10L-12 30 M0 10L12 30',
      'M-26 30L-3 4L24 30 M-3 4L4 -16L19 -7L26 -17 M4 -16L-17 -7L-20 4 M5 -30L5 -29 M23 -15L31 30',
      'M-28 26H-8V6H12V-14H32 M-22 0L3 -25 M-14 -25H3V-8',
      'M-20 14L-4 -13L15 14H-20 M15 14L24 -20H14 M-9 -20H1']
    labels.forEach((name,i)=>{
      const b=held([1187,1206,1230,1254][i],1499-2*i,16,18),y=1058+184*i+37*(1-b)
      if(!b)return
      dot(180,y,59,'#172305',b)
      c.save();c.translate(180,y);c.strokeStyle=green;c.globalAlpha=b;c.lineWidth=5;c.lineJoin='round';c.lineCap='round'
      c.stroke(new Path2D(icons[i]))
      if(i===3)for(const x of [-20,18]){c.beginPath();c.arc(x,14,15,0,Math.PI*2);c.stroke()}
      c.restore()
      text(name,275,y-25,en?43:48,white,b,660,'left',460)
      text(time(r.durations[i]),275,y+42,36,gray,b,550,'left')
      text(r.counts[i]+L(' 次','×'),954,y,54,green,b,700,'right',191)
      if(i<3)line(275,y+97,952,y+97,1.6,'#36353a',b)
    })
  }
  if(f>=1602&&f<1819){
    const a=held(1602,1818,24,17)
    text(L('站立','Stand'),540,829,60,white,a)
    text(L('全年累计步数','Total steps this year'),540,960,44,gray,a)
    if(r.steps!=null){
      number(r.steps,'',1128,158,0,blue,a,1602,1704)
      text(L('步（估算）','steps (estimated)'),540,1284,43,blue,a)
    }else text(L('暂无步数记录','No steps recorded'),540,1128,72,white,a)
    bars(true,1608,1817)
  }
  if(f>=1841&&f<2128){
    const a=held(1841,2127),b=held(1883,2127,15,12)
    if(r.km==null)text(L('暂无步行与跑步距离','No walking or running distance'),540,1163,54,gray,a)
    else{
      text(L('步行与跑步共约 '+fmt(r.km)+' 公里','Walking & running · '+fmt(r.km)+' km'),540,1032,52,white,a)
      text(L('相当于','Equivalent to'),540,1163,43,gray,b)
      number(r.marathons,L('个全马',r.marathons===1?'marathon':'marathons'),1354,en?194:215,en?46:56,blue,b,1883,1965,true)
      text(L('全程马拉松  ·  42.195 公里','One marathon  ·  42.195 km'),540,1591,37,gray,b)
    }
  }
  if(f>=2199){
    const lead=r.sessions?L(r.sessions+' 次运动，每一次都算数',r.sessions+' '+sessions+'. Each one counts.'):L('每一步都算数','Every step counts.')
    text(lead,540,1281,49,white,held(2199,2352,12,38))
    text(L((r.year+1)+' 见','See you in '+(r.year+1)),540,1430,en?102:129,white,held(2208,2352,17,38),740)
    text(L('数据来源 · Apple 健康','Data from Apple Health'),540,1579,36,gray,held(2220,2352,15,38))
  }
}
