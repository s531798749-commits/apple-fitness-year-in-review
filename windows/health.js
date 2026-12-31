// Offline, incremental Apple Health reader. No filesystem paths or free text go into the report.
'use strict'
const FitnessHealth = (() => {
  const invalid = () => { throw Error('health') }
  const crcTable = Uint32Array.from({length:256}, (_, n) => {
    for (let i=0;i<8;i++) n=(n>>>1)^((n&1)?0xedb88320:0)
    return n
  })
  async function xmlSource(file) {
    const view = async (pos,size) => new DataView(await file.slice(pos,pos+size).arrayBuffer())
    const u32 = (v,i) => v.getUint32(i,true), u16 = (v,i) => v.getUint16(i,true)
    const u64 = (v,i) => Number(v.getBigUint64(i,true))
    if (file.size<10) invalid()
    if (u32(await view(0,4),0)!==0x04034b50) return {stream:file.stream(),size:file.size}
    const start=Math.max(0,file.size-65557), end=await view(start,file.size-start)
    let i=end.byteLength-22
    while (i>=0 && (u32(end,i)!==0x06054b50 || i+22+u16(end,i+20)!==end.byteLength)) i--
    if(i<0) invalid()
    let offset=u32(end,i+16), length=u32(end,i+12)
    if(offset===0xffffffff || length===0xffffffff) {
      const locator=await view(start+i-20,20)
      if(u32(locator,0)!==0x07064b50) invalid()
      const record=await view(u64(locator,8),56)
      if(u32(record,0)!==0x06064b50) invalid()
      offset=u64(record,48);length=u64(record,40)
    }
    if(length>64*1024*1024 || length+offset>file.size) invalid()
    const dir=await view(offset,length), entries=[], decoder=new TextDecoder()
    for(let j=0;j<length;) {
      if(u32(dir,j)!==0x02014b50) invalid()
      const n=u16(dir,j+28), extra=u16(dir,j+30), tail=j+46+n
      const name=decoder.decode(new Uint8Array(dir.buffer,j+46,n))
      if(/\.xml$/i.test(name) && !/export_cda\.xml$|__MACOSX\/|\/\._/i.test(name)) {
        const entry={name,method:u16(dir,j+10),crc:u32(dir,j+16),packed:u32(dir,j+20),
          size:u32(dir,j+24),pos:u32(dir,j+42),locked:u16(dir,j+8)&1}
        for(let k=tail;k<tail+extra;k+=4+u16(dir,k+2)){
          if(u16(dir,k)!==1) continue
          let at=k+4
          for(const key of ['size','packed','pos']) if(entry[key]===0xffffffff) {
            entry[key]=u64(dir,at);at+=8
          }
        }
        entries.push(entry)
      }
      j=tail+extra+u16(dir,j+32)
    }
    const primary=entries.filter(e=>/(^|\/)(export|导出)\.xml$/i.test(e.name))
    const matches=primary.length?primary:entries
    if(matches.length!==1 || matches[0].locked) invalid()
    const {method,crc,packed,size,pos}=matches[0], head=await view(pos,30)
    const data=pos+30+u16(head,26)+u16(head,28)
    if(u32(head,0)!==0x04034b50 || data+packed>offset || ![0,8].includes(method))invalid()
    const stream=file.slice(data,data+packed).stream()
    return {size,crc,stream:method?stream.pipeThrough(new DecompressionStream('deflate-raw')):stream}
  }
  const round1=x=>Math.sign(x)*Math.round(Math.abs(x)*10)/10
  const median=a=>{a.sort((a,b)=>a-b);return (a[a.length>>1]+a[(a.length-1)>>1])/2}
  function trend(rows) {
    if(!rows.length) return null
    rows.sort((a,b)=>a[0]-b[0] || a[1]-b[1])
    const first=rows[0],last=rows.at(-1), begin=Math.floor(first[0]/86400), end=Math.floor(last[0]/86400)
    const initial=round1((begin===end?last:first)[1]), final=round1(last[1])
    const daily=new Map(), weeks=new Map(), points=[[0,first[1]]]
    for(const [t,v] of rows) {
      const d=Math.floor(t/86400)
      if(daily.has(d))continue
      daily.set(d,v)
      if(d===begin || d===end)continue
      const week=Math.floor((d-begin)/7)
      if(!weeks.has(week))weeks.set(week,[[],[]])
      const [x,y]=weeks.get(week);x.push(d-begin);y.push(v)
    }
    for(const [x,y] of weeks.values())points.push([median(x),median(y)])
    if(begin!==end)points.push([end-begin,last[1]])
    return {begin,end,initial,final,delta:round1(final-initial),points,count:daily.size}
  }
  // Each lower-priority source contributes only the uncovered time in each interval.
  function aggregate(sources,days) {
    const values=Array(days).fill(null)
    let covered=[], total=0
    for(const name of [...sources.keys()].sort()){
      const rows=sources.get(name)
      for(const [s,e,v] of rows) {
        let lo=0,hi=covered.length
        while(lo<hi){const m=(lo+hi)>>>1;if(covered[m][1]<=s)lo=m+1;else hi=m}
        let overlap=0
        for(let k=lo;k<covered.length && covered[k][0]<e;k++)
          overlap+=Math.max(0,Math.min(covered[k][1],e)-Math.max(covered[k][0],s))
        const add=e===s?(lo<covered.length && covered[lo][0]<=s?0:v):v*(1-overlap/(e-s))
        total+=add;values[Math.floor(s/86400)]+=add
      }
      const merged=[]
      for(const r of covered.concat(rows).sort((a,b)=>a[0]-b[0])){
        if(r[1]<=r[0])continue
        const last=merged.at(-1)
        if(last && last[1]>=r[0])last[1]=Math.max(last[1],r[1])
        else merged.push([r[0],r[1]])
      }
      covered=merged
    }
    return {values,total:sources.size?total:null}
  }
  function workouts(groups,days) {
    const counts=[],raw=[]
    for(const group of groups){
      const slots=[]
      for(const [s,e,v] of group.sort((a,b)=>a[0]-b[0]||a[1]-b[1]||a[2]-b[2])){
        const last=slots.at(-1)
        if(last && s<last[1]){last[1]=Math.max(last[1],e);last[2]=(last[1]-last[0])/60}
        else slots.push([s,e,v])
      }
      for(const [s] of slots)days[Math.floor(s/86400)]++
      counts.push(slots.length);raw.push(slots.reduce((a,b)=>a+b[2],0))
    }
    const sum=a=>a.reduce((x,y)=>x+y,0)
    const minutes=Math.round(sum(raw)), durations=raw.map(Math.floor)
    const order=raw.map((v,i)=>[i,v-durations[i]]).sort((a,b)=>b[1]-a[1])
    for(const [i] of order.slice(0,minutes-sum(durations)))durations[i]++
    return {counts,durations,days,minutes,sessions:sum(counts),active:days.filter(Boolean).length}
  }
  const factor={kcal:1,kJ:1/4.184,cal:0.001}
  const types=['BodyMass','BodyFatPercentage','StepCount','DistanceWalkingRunning','ActiveEnergyBurned']
  const groupMap=new Map([['TraditionalStrengthTraining',0],['Walking',1],['Running',1],
    ['Stairs',2],['StairClimbing',2],['Cycling',3]])
  const dateOnly=s=>String(s||'').slice(0,10)
  function stamp(s){
    const text=dateOnly(s), t=Date.parse(text+'T00:00:00Z')
    if(!Number.isFinite(t)||new Date(t).toISOString().slice(0,10)!==text)return NaN
    if(s.length<19)return t/1000
    const h=+s.slice(11,13),m=+s.slice(14,16),sec=+s.slice(17,19)
    if(h<0||h>23||m<0||m>59||sec<0||sec>59)return NaN
    return t/1000+h*3600+m*60+sec
  }
  const number=s=>s!=null && s!=='' && +s>=0 && +s<1e8?+s:NaN
  async function parseHealth(file,year=0,onProgress=()=>{}) {
    const input=await xmlSource(file), decoder=new TextDecoder('utf-8',{fatal:true})
    const groups=[[],[],[],[]], measurements=[[],[]], db=[new Map(),new Map(),new Map()]
    let root=false,closed=false,start,until,summary,excluded=0,ignored=0
    function visit(raw,kind) {
      if(kind==='HealthData'){if(root)invalid();root=true;return}
      if(kind==='/HealthData'){closed=true;return}
      if(kind==='Record' && !/Identifier(BodyMass|BodyFatPercentage|StepCount|DistanceWalkingRunning|ActiveEnergyBurned)["']/.test(raw))return
      if(!root||closed)invalid()
      const a=Object.create(null)
      for(const m of raw.matchAll(/\s([a-zA-Z]+)\s*=\s*(?:"([^"]*)"|'([^']*)')/g))a[m[1]]=m[2]??m[3]
      if(kind==='ExportDate'){
        if(summary || !Number.isFinite(stamp(a.value)))invalid()
        const exported=+a.value.slice(0,4)
        year=Number(year)||exported
        if(year<1900 || exported>2200 || year>exported || !Number.isInteger(year))invalid()
        start=Date.UTC(year,0,1)/1000
        until=(year===exported?stamp(dateOnly(a.value))+86400:Date.UTC(year+1,0,1)/1000)-start
        summary=Array(until/86400).fill(null)
        return
      }
      if(!summary)invalid()
      const date=kind==='ActivitySummary'?a.dateComponents:a.startDate
      if(!date || +date.slice(0,4)!==year)return
      const s=stamp(date)-start
      if(!(s>=0 && s<until))return
      const day=Math.floor(s/86400)
      if(kind==='ActivitySummary'){
        const value=number(a.activeEnergyBurned)*factor[a.activeEnergyBurnedUnit||'kcal']
        if(Number.isFinite(value))summary[day]=value
        return
      }
      const e=Math.min(stamp(a.endDate)-start,Date.UTC(year+1,0,1)/1000-start)
      if(kind==='Workout'){
        const group=groupMap.get((a.workoutActivityType||'').replace(/^HKWorkoutActivityType/,''))
        if(group==null){excluded++;return}
        if(!(e>=s)){ignored++;return}
        const duration=number(a.duration)*({s:1/60,min:1,h:60,hr:60}[a.durationUnit||'min'])
        groups[group].push([s,e,Number.isFinite(duration)?duration:(e-s)/60])
        return
      }
      const type=types.indexOf((a.type||'').replace(/^HKQuantityTypeIdentifier/,''))
      if(type<0)return
      let v=number(a.value)
      if(type<2){
        if(!type)v*=({kg:1,g:0.001,lb:0.45359237,lbs:0.45359237,st:6.35029318}[a.unit])
        else if(!['%','1','percent',''].includes(a.unit||''))v=NaN
        else if(v<=1)v*=100
        if(v>0 && v<(type?100:1000))measurements[type].push([s,v]);else ignored++
        return
      }
      v*=[{count:1},{km:1,m:0.001,mi:1.609344},factor][type-2][a.unit||(type===4?'kcal':'')]
      if(!(e>=s) || !Number.isFinite(v)){ignored++;return}
      const src=a.sourceName||'', index=['Watch','iPhone','Keep','Sigma'].findIndex(x=>src.includes(x))
      const key=index<0?'4'+src:String(index), data=db[type-2]
      if(!data.has(key))data.set(key,[])
      data.get(key).push([s,e,v])
    }
    let pending='',read=0,crc=0xffffffff,update=0
    for await(const chunk of input.stream){
      read+=chunk.length
      if(read>input.size)invalid()
      if(input.crc!=null)for(let j=0;j<chunk.length;j++)crc=(crc>>>8)^crcTable[(crc^chunk[j])&255]
      pending+=decoder.decode(chunk,{stream:true})
      const end=pending.lastIndexOf('>')+1
      const text=pending.slice(0,end);pending=pending.slice(end)
      if(pending.length>4*1024*1024 || /<!ENTITY\s/i.test(text))invalid()
      for(const m of text.matchAll(/<(\/?HealthData|ExportDate|Record|Workout|ActivitySummary)(?=[\s/>])[^>]*>/g))visit(m[0],m[1])
      if(performance.now()-update>100){
        onProgress(read/input.size);update=performance.now();await new Promise(r=>setTimeout(r,0))
      }
    }
    if(!closed || !summary || (pending+decoder.decode()).trim() || read!==input.size ||
      (input.crc!=null && ((crc^0xffffffff)>>>0)!==input.crc))invalid()
    const n=summary.length, tx=workouts(groups,Array(n).fill(0))
    const [walk,dist,cal]=db.map(d=>aggregate(d,n))
    const energy=summary.map((value,i)=>value??cal.values[i])
    const months=Array.from({length:12},()=>({steps:0,kcal:0,days:[]}))
    let peakIndex=-1,total=0
    for(let i=0;i<n;i++){
      const m=months[new Date((start+i*86400)*1000).getUTCMonth()]
      m.steps+=walk.values[i]||0;m.kcal+=energy[i]||0;m.days.push(i)
      if(energy[i]!=null && (peakIndex===-1 || energy[i]>energy[peakIndex]))peakIndex=i
      total+=energy[i]||0
    }
    const [weight,fat]=measurements.map(trend)
    if(!weight&&!fat&&!tx.sessions&&peakIndex<0&&walk.total==null&&dist.total==null)invalid()
    return {...tx,year,months,peakIndex,energy,weight,fat,excluded,ignored,missing:summary.filter(x=>x==null).length,
      kcal:peakIndex<0?null:Math.round(total),peak:peakIndex<0?null:Math.round(energy[peakIndex]),
      steps:walk.total==null?null:Math.round(walk.total),km:dist.total==null?null:Math.round(dist.total),
      marathons:dist.total==null?null:round1(dist.total/42.195)}
  }
  return {parseHealth}
})()
if(typeof module!=='undefined')module.exports=FitnessHealth
