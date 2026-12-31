// A fixed-frame H.264 + optional stereo AAC MP4 writer. No network or external codecs.
'use strict'
const FitnessVideo=(()=>{
  const u8=(...args)=>Uint8Array.of(...args)
  const u16=n=>u8(n>>>8,n)
  const u32=n=>u8(n>>>24,n>>>16,n>>>8,n)
  const bytes=s=>new TextEncoder().encode(s)
  const zeros=n=>new Uint8Array(n)
  function join(...arrays){
    const out=zeros(arrays.reduce((n,a)=>n+a.length,0))
    let off=0
    for(const a of arrays){out.set(a,off);off+=a.length}
    return out
  }
  function box(type,...parts){
    return join(u32(8+parts.reduce((n,a)=>n+a.length,0)),bytes(type),...parts)
  }
  const full=(tag,...p)=>box(tag,u32(0),...p)
  const matrix=join(u32(65536),zeros(12),u32(65536),zeros(12),u32(0x40000000))
  const duration=39200, frames=2352
  function videoStsd(t){
    return box('avc1',zeros(6),u16(1),zeros(16),u16(t.w),u16(t.h),
      u32(72<<16),u32(72<<16),u32(0),u16(1),zeros(32),u16(24),u16(65535),
      box('avcC',t.config))
  }
  function audioStsd(t){
    const desc=(tag,data)=>join(u8(tag,data.length),data)
    const config=desc(4,join(u8(0x40,0x15,0,0,0),u32(160000),u32(160000),
      desc(5,t.config||u8(0x11,0x90))))
    const es=desc(3,join(u16(2),u8(0),config,desc(6,u8(2))))
    return box('mp4a',zeros(6),u16(1),zeros(8),u16(2),u16(16),zeros(4),u32(48000*65536),full('esds',es))
  }
  function track(t,offset){
    const sound=!t.w, count=t.data.length
    const rate=sound?48000:60, span=sound?1024:1
    const header=box('tkhd',u32(7),zeros(8),u32(sound?2:1),u32(0),u32(duration),
      zeros(12),u16(sound?256:0),u16(0),matrix,u32(t.w*65536),u32(t.h*65536))
    const media=full('mdhd',zeros(8),u32(rate),u32(count*span),u16(0x55c4),u16(0))
    const handler=full('hdlr',u32(0),bytes(sound?'soun':'vide'),zeros(12),bytes(sound?'Audio\0':'Video\0'))
    const desc=full('stsd',u32(1),sound?audioStsd(t):videoStsd(t))
    const sampleTable=box('stbl',desc,full('stts',u32(1),u32(count),u32(span)),
      full('stsc',u32(1),u32(1),u32(count),u32(1)),
      full('stsz',u32(0),u32(count),...t.data.map(d=>u32(d.length))),
      full('stco',u32(1),u32(offset)),sound?zeros(0):full('stss',u32(t.keys.length),...t.keys.map(u32)))
    const info=box('minf',sound?full('smhd',zeros(4)):box('vmhd',u32(1),zeros(8)),
      box('dinf',full('dref',u32(1),box('url ',u32(1)))),sampleTable)
    const trim=sound?box('edts',full('elst',u32(1),u32(duration),u32(t.delay||0),u32(65536))):zeros(0)
    return box('trak',header,trim,box('mdia',media,handler,info))
  }
  function mp4(v,a){
    if(v.data.length!==frames || !v.config || !v.keys.length)throw Error('video')
    const type=box('ftyp',bytes('isom'),u32(512),bytes('isomiso2avc1mp41'))
    const mvhd=full('mvhd',zeros(8),u32(1000),u32(duration),u32(65536),u16(256),zeros(10),matrix,zeros(24),u32(3))
    const size=t=>t.data.reduce((s,d)=>s+d.length,0)
    const tracks=pos=>box('moov',mvhd,track(v,pos),a?track(a,pos+size(v)):zeros(0))
    const moov=tracks(type.length+tracks(0).length+8)
    return new Blob([type,moov,u32(8+size(v)+(a?size(a):0)),bytes('mdat'),...v.data,...(a?a.data:[])],{type:'video/mp4'})
  }
  const wait=()=>new Promise(r=>setTimeout(r,1))
  async function audio(file,signal){
    if(!file)return null
    try{
      const config={codec:'mp4a.40.2',sampleRate:48000,numberOfChannels:2,bitrate:160000}
      if(!(await AudioEncoder.isConfigSupported(config)).supported)throw Error()
      const ctx=new OfflineAudioContext(2,1,48000)
      const buffer=await ctx.decodeAudioData(await file.arrayBuffer())
      const n=duration*48, used=Math.min(n,buffer.length), fade=Math.min(192000,used/2)
      if(!used)throw Error()
      const channels=[buffer.getChannelData(0),buffer.getChannelData(Math.min(1,buffer.numberOfChannels-1))]
      const a={data:[],w:0,h:0};let failure
      const encoder=new AudioEncoder({error:e=>{failure=e},output:(chunk,info)=>{
        if(!a.data.length)a.delay=Math.max(0,Math.round(-chunk.timestamp*.048))
        if(info.decoderConfig?.description)a.config=new Uint8Array(info.decoderConfig.description)
        const b=zeros(chunk.byteLength);chunk.copyTo(b);a.data.push(b)
      }})
      try{
        encoder.configure(config)
        for(let s=0;s<n;s+=1024){
          signal.throwIfAborted()
          if(failure)throw failure
          while(encoder.encodeQueueSize>16 && !failure)await wait()
          const samples=new Float32Array(2048)
          for(let j=0;j<1024&&j+s<used;j++){
            const p=s+j, gain=p<=used-fade?1:(1-Math.cos(Math.PI*(used-p)/fade))*.5
            samples[j]=channels[0][p]*gain;samples[1024+j]=channels[1][p]*gain
          }
          const packet=new AudioData({format:'f32-planar',sampleRate:48000,numberOfFrames:1024,numberOfChannels:2,
            timestamp:Math.round(s/0.048),data:samples})
          encoder.encode(packet);packet.close()
        }
        await encoder.flush()
      }finally{if(encoder.state!=='closed')encoder.close()}
      if(failure || a.data.length*1024<n)throw Error()
      return a
    }catch(e){signal.throwIfAborted();throw Error('audio',{cause:e})}
  }

  let media
  function data(){
    if(media)return media
    const result=zeros(motionTracks.length)
    let at=0
    for(const part of motionParts){
      const raw=atob(part)
      for(let i=0;i<raw.length;i++)result[at++]=raw.charCodeAt(i)
    }
    if(at!==result.length)throw Error('assets')
    media=result;return result
  }
  const pts=i=>Math.round(i*1e6/60)
  async function decode(meta,from,end,draw,queued,signal){
    const config=u8(...meta.config)
    const codec='avc1.'+Array.from(config.slice(1,4),n=>n.toString(16).padStart(2,'0')).join('')
    let failure,seen=0
    const decoder=new VideoDecoder({error:e=>{failure=e},output:frame=>{
      const i=Math.round(frame.timestamp*60/1e6)
      try{if(i>=from&&!failure){draw(frame,i);seen++}}catch(e){failure=e}finally{frame.close()}
    }})
    try{
      decoder.configure({codec,description:config,optimizeForLatency:true})
      const keys=new Set(meta.keys),first=Math.max(...meta.keys.filter(i=>i<=from))
      let offset=meta.offset+meta.sizes.slice(0,first).reduce((a,b)=>a+b,0)
      for(let i=first;i<end;i++){
        while(!failure && (decoder.decodeQueueSize>4 || queued()>5)){
          signal.throwIfAborted();await wait()
        }
        signal.throwIfAborted()
        if(failure)throw failure
        const next=offset+meta.sizes[i]
        decoder.decode(new EncodedVideoChunk({type:keys.has(i)?'key':'delta',timestamp:pts(i),
          duration:pts(i+1)-pts(i),data:data().subarray(offset,next)}))
        offset=next
      }
      await decoder.flush()
      if(failure)throw failure
      if(seen!==end-from)throw Error('video')
    }finally{if(decoder.state!=='closed')decoder.close()}
  }

  async function render({report,lang,width,file,progress,signal,canvas}){
    const w=width,h=w*16/9, v={w,h,data:[],keys:[]}
    const config={codec:w===1080?'avc1.64002a':'avc1.640034',width:w,height:h,framerate:60,
      bitrate:w===1080?11000000:28000000,latencyMode:'realtime',avc:{format:'avc'}}
    if(!globalThis.VideoEncoder || !globalThis.VideoDecoder || !(await VideoEncoder.isConfigSupported(config)).supported)throw Error('codec')
    const a=await audio(file,signal)
    canvas.width=w;canvas.height=h
    const c=canvas.getContext('2d',{alpha:false})
    c.setTransform(w/1080,0,0,w/1080,0,0)
    let failure,previous=-1
    const encoder=new VideoEncoder({error:e=>{failure=e},output:(chunk,info)=>{
      if(info.decoderConfig?.description)v.config=new Uint8Array(info.decoderConfig.description)
      if(chunk.timestamp<=previous)failure=Error('video')
      previous=chunk.timestamp
      if(chunk.type==='key')v.keys.push(v.data.length+1)
      const b=zeros(chunk.byteLength);chunk.copyTo(b);v.data.push(b)
    }})
    try{
      encoder.configure(config)
      const queue=()=>{if(failure)throw failure;return encoder.encodeQueueSize}
      const draw=(frame,i)=>{
        signal.throwIfAborted()
        if(failure)throw failure
        c.drawImage(frame,0,0,1080,1920)
        FitnessDraw(c,report,lang,i)
        const vf=new VideoFrame(canvas,{timestamp:pts(i),duration:pts(i+1)-pts(i)})
        try{encoder.encode(vf,{keyFrame:i%120===0})}finally{vf.close()}
        if(i%12===0)progress(i/frames)
      }
      const intro=!report.weight&&!report.fat
      if(intro)await decode(motionTracks.intro,0,505,draw,queue,signal)
      await decode(motionTracks.plate,intro?505:0,frames,draw,queue,signal)
      await encoder.flush()
      if(failure)throw failure
      signal.throwIfAborted()
      return mp4(v,a)
    }finally{if(encoder.state!=='closed')encoder.close()}
  }
  return {render}
})()
