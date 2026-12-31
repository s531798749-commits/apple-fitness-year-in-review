const test = require('node:test')
const assert = require('node:assert/strict')
const {readFileSync} = require('node:fs')
const {parseHealth} = require('../windows/health.js')
function xml(rows, date = '2024-02-29') {
  return new Blob(['<HealthData><ExportDate value="'+date+' 20:00:00 +0800"/>'+rows+'</HealthData>'])
}
function sample(type, value, unit, src='Watch', from='10:00', to='11:00') {
  return '<Record sourceName="'+src+'" type="HKQuantityTypeIdentifier'+type+'" unit="'+unit+'" value="'+value+'" startDate="2024-02-29 '+from+':00 +0800" endDate="2024-02-29 '+to+':00 +0800"/>'
}
test('synthetic ZIP matches native output', async()=>{
 const x=await parseHealth(new Blob([readFileSync('build/synthetic.zip')]))
 assert.deepEqual([x.year,x.sessions,x.minutes,x.active,x.steps,x.kcal,x.peak,x.km,x.marathons],
  [2025,262,15987,210,3299469,249285,1593,2359,55.9])
 assert.deepEqual(x.counts,[132,76,36,18])
 assert.deepEqual(x.durations,[9959,3607,1102,1319])
 assert.equal(x.fat.delta,-2.6)
})
test('leap year, device overlap, body, units and explicit zero',async()=>{
 const x=await parseHealth(xml(sample('StepCount',900,'count')+sample('StepCount',800,'count','iPhone','10:30','11:30')+
 sample('ActiveEnergyBurned',418.4,'kJ')+sample('DistanceWalkingRunning',0,'m')+sample('BodyFatPercentage',0.185,'%')))
 assert.equal(x.days.length,60);assert.equal(x.steps,1300);assert.equal(x.kcal,100)
 assert.equal(x.km,0);assert.equal(x.weight,null);assert.equal(x.fat.final,18.5)
})
test('invalid inputs fail without a partial report',async()=>{
 for (const data of [new Blob(['truncated']),xml(''),xml(sample('StepCount',1,'count'),'2024-02-30'),
 new Blob(['<!DOCTYPE HealthData [<!ENTITY foo "data">]><HealthData/>'])])await assert.rejects(parseHealth(data))
})
test('combined walking and running, adjacent sessions and excluded workout',async()=>{
 const workout=(k,s,e)=>'<Workout workoutActivityType="HKWorkoutActivityType'+k+'" startDate="2024-01-01 '+s+':00 +0800" endDate="2024-01-01 '+e+':00 +0800"/>'
 const stats=await parseHealth(xml(workout('Walking','07:00','07:30')+workout('Running','07:20','07:50')+
   workout('Walking','07:50','08:00')+workout('Yoga','09:00','10:00')))
 assert.deepEqual([stats.sessions,stats.active,stats.minutes,stats.excluded],[2,1,60,1])
})
test('daily summaries take priority and prevent double counting',async()=>{
 const x=await parseHealth(xml('<ActivitySummary dateComponents="2024-02-29" activeEnergyBurned="57"/>'+sample('ActiveEnergyBurned',999,'kcal')))
 assert.equal(x.kcal,57);assert.equal(x.peakIndex,59)
})
test('reject corrupted ZIP and future years',async()=>{
 const file=readFileSync('build/synthetic.zip')
 await assert.rejects(parseHealth(new Blob([file]),2027))
 file[file.indexOf(Buffer.from([80,75,1,2]))+16]^=1
 await assert.rejects(parseHealth(new Blob([file])))
})
test('fixed animation tracks cover every frame, with no music track',()=>{
 const vm=require('node:vm'),dir='windows/media/'
 const ctx=vm.createContext({motionParts:[]})
 const meta=vm.runInContext(readFileSync(dir+'tracks.js','utf8')+';motionTracks',ctx)
 for(const name of meta.parts)vm.runInContext(readFileSync(dir+name,'utf8'),ctx)
 const b=Buffer.from(ctx.motionParts.join(''),'base64')
 assert.equal(b.length,meta.length)
 let offset=0
 for(const [name,size] of [['plate',2352],['intro',505]]){
   const track=meta[name]
   assert.equal(track.sizes.length,size)
   assert.equal(track.offset,offset)
   assert.equal(track.keys[0],0)
   for(const length of track.sizes){
     const end=offset+length
     while(offset<end)offset+=4+b.readUInt32BE(offset)
     assert.equal(offset,end)
   }
 }
 assert.equal(offset,b.length)
})
