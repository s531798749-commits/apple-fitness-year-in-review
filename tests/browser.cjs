// Run with Playwright and a local Chrome or Edge install. Only synthetic data is used.
const {chromium}=require('playwright-core')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const assert=require('node:assert/strict')
const fs=require('node:fs')
const dest=process.env.CHECK_DIR || 'build/browser-test'
const lang=process.env.LANG_UI||'en',size=process.env.SIZE||'1080'
const engine=process.env.ENGINE||'chrome'
// Use a constant test signal so the output fade can be measured independently of the source.
function testWave(){
  const rate=48000, length=rate*40
  const wav=Buffer.alloc(44+length*2)
  wav.write('RIFF');wav.writeUInt32LE(wav.length-8,4);wav.write('WAVEfmt ',8)
  wav.writeUInt32LE(16,16);wav.writeUInt16LE(1,20);wav.writeUInt16LE(1,22)
  wav.writeUInt32LE(rate,24);wav.writeUInt32LE(rate*2,28)
  wav.writeUInt16LE(2,32);wav.writeUInt16LE(16,34)
  wav.write('data',36);wav.writeUInt32LE(length*2,40)
  for(let i=0;i<length;i++)wav.writeInt16LE(Math.round(6000*Math.sin(2*Math.PI*440*i/rate)),44+i*2)
  return {name:'test.wav',mimeType:'audio/wav',buffer:wav}
}

async function verifyFade(page,mp4){
  // Reopen the saved video and measure actual decoded levels, without network access.
  const input=await page.evaluateHandle(()=>{
    const f=document.createElement('input')
    f.type='file';f.hidden=true;document.body.appendChild(f)
    return f
  })
  await input.setInputFiles(mp4)
  const levels=await input.evaluate(async f=>{
    const context=new OfflineAudioContext(2,1,48000)
    const decoded=await context.decodeAudioData(await f.files[0].arrayBuffer())
    f.remove()
    const samples=decoded.getChannelData(0)
    return [1,20,35,36,37,38,39,39.1].map(t=>{
      const index=Math.round(t*decoded.sampleRate)
      const section=samples.subarray(index,index+2400)
      if(section.length!==2400)throw Error('Short audio track')
      return Math.sqrt(section.reduce((s,x)=>s+x*x,0)/section.length)
    })
  })
  console.log('Audio levels',levels.map(n=>n.toFixed(4)))
  assert.ok(levels[0]>.05)
  assert.ok(levels.slice(1,3).every(x=>Math.abs(x/levels[0]-1)<.08))
  for(let i=3;i<levels.length;i++)assert.ok(levels[i]<levels[i-1])
  assert.ok(levels.at(-1)<.01*levels[0])
}

;(async()=>{
  fs.mkdirSync(dest,{recursive:true})
  const browser=await chromium.launch({channel:engine,headless:true,args:['--disable-background-networking','--disable-sync']})
  try{
    const page=await browser.newPage({viewport:{width:1270,height:890},acceptDownloads:true})
    const errors=[]
    page.on('pageerror',e=>{errors.push(e);console.log(e.message)})
    page.on('console',m=>{if(m.type()==='error')console.log(m.text().slice(0,260))})
    page.on('request',req=>{if(/^https?:/.test(req.url()))errors.push('Unexpected network request')})
    await page.goto(pathToFileURL(path.resolve('Windows.html')).href)
    await page.click('#'+lang,{timeout:4000})
    await page.click('#sample')
    await page.waitForSelector('#render:enabled')
    await page.screenshot({path:path.join(dest,'home.png')})
    await page.setInputFiles('#file','build/synthetic.zip')
    await page.waitForFunction(()=>document.querySelector('#render').disabled===false && document.querySelector('#fileName').textContent.includes('synthetic'))
    assert.match(await page.textContent('#summary'),/262/)
    const stats=await page.evaluate(()=>FitnessHealth.parseHealth(document.querySelector('#file').files[0]))
    assert.equal(stats.steps,3299469)
    if(process.env.NO_BODY){
      const xml='<HealthData><ExportDate value="2025-10-02"/><Record type="HKQuantityTypeIdentifierStepCount" value="321" unit="count" startDate="2025-10-01 09:00:00" endDate="2025-10-01 09:15:00"/></HealthData>'
      await page.setInputFiles('#file',{name:'steps.xml',mimeType:'application/xml',buffer:Buffer.from(xml)})
      await page.waitForFunction(()=>document.querySelector('#summary').textContent.includes('321'))
    }
    await page.selectOption('#size',size)
    if(process.env.TEST_TONE)await page.setInputFiles('#music',testWave())
    else if(process.env.AUDIO)await page.setInputFiles('#music',process.env.AUDIO)
    await page.click('#render')
    await page.waitForFunction(()=>!document.querySelector('#save').hidden || document.querySelector('#status').dataset.error==='true',null,{timeout:600000})
    console.log('status',await page.textContent('#status'))
    assert.equal(await page.isVisible('#save'),true)
    await page.waitForFunction(()=>document.querySelector('video').readyState>=1)
    const info=await page.evaluate(()=>{const v=document.querySelector('video');return [v.videoWidth,v.videoHeight,v.duration]})
    assert.deepEqual(info,[Number(size),Number(size)*16/9,39.2])
    console.log('Verified video',info)
    const link=page.waitForEvent('download')
    await page.click('#save')
    const saved=path.join(dest,'report.mp4')
    await (await link).saveAs(saved)
    if(process.env.TEST_TONE)await verifyFade(page,saved)
    await page.screenshot({path:path.join(dest,'render.png')})
    assert.equal(errors.length,0)
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
