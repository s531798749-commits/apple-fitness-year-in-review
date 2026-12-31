"""Build a deterministic, completely fictional year for local testing."""
from pathlib import Path

from datetime import date,timedelta,datetime
from math import sin,cos
from random import Random
from zipfile import ZipFile,ZIP_DEFLATED
Path('build').mkdir(exist_ok=True)
r=Random(276)
x=['<?xml version="1.0" encoding="UTF-8"?>','<HealthData locale="zh_CN"><ExportDate value="2025-12-31 23:59:59 +0800"/>']
def stamp(d,h,m=0): return datetime(d.year,d.month,d.day,h,m)
def add(kind,unit,v,t,length):
 end=t+timedelta(minutes=length)
 x.append(f'<Record type="HKQuantityTypeIdentifier{kind}" sourceName="Example Watch" unit="{unit}" startDate="{t} +0800" endDate="{end} +0800" value="{v}"/>')
base=date(2025,1,1)
sweat=[];steps=[];km=[];calendar=[];w=[];b=[]
for j in range(365):
 d=base+timedelta(days=j)
 k=round(655+248*sin(j/17)+80*sin(j/57)+r.randint(-180,200))
 if j==216:k=1593
 sweat.append(k)
 x.append(f'<ActivitySummary dateComponents="{d}" activeEnergyBurned="{k}" activeEnergyBurnedUnit="kcal"/>')
 n=max(800,round(8400+2550*sin(j/23)+1680*cos(j/9)+r.randint(-2600,3300)))
 steps.append(n);km.append(round(n*(.67+r.random()*.09)/1000,3))
 add('StepCount','count',n,stamp(d,7),780);add('DistanceWalkingRunning','km',km[-1],stamp(d,7),780)
 if j in (2,362) or (3<j<361 and r.random()<.66):
  mass=round(68.4+.77*sin(j/27)+.32*cos(j/9)-4.2*j/365+r.uniform(-.45,.45),1)
  fat=round(22.8+.63*sin(j/22)-.45*cos(j/12)-2.7*j/365+r.uniform(-.45,.45),1)
  w.append([str(d),mass]);b.append([str(d),fat])
  add('BodyMass','kg',mass,stamp(d,6,40),0);add('BodyFatPercentage','%',fat,stamp(d,6,42),0)
 calendar.append(0)
classes=['TraditionalStrengthTraining','Walking','StairClimbing','Cycling']; counts=[132,76,36,18];mins=[0]*4
for i,num in enumerate(counts):
 for idx,j in enumerate(r.sample(range(365),num)):
  d=base+timedelta(days=j);t=stamp(d,[7,11,15,18][i]);calendar[j]+=1
  m=r.randint([48,20,18,47][i],[102,78,43,117][i]);mins[i]+=m
  kind='Running' if i==1 and idx%4==2 else classes[i]
  x.append(f'<Workout workoutActivityType="HKWorkoutActivityType{kind}" startDate="{t} +0800" endDate="{t+timedelta(minutes=m)} +0800" duration="{m}" durationUnit="min"/>')
x.append('</HealthData>')
with ZipFile('build/synthetic.zip','w',ZIP_DEFLATED) as z:z.writestr('apple_health_export/export.xml','\n'.join(x))
print('Created build/synthetic.zip')
