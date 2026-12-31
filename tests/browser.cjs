// Run with Playwright and a local Chrome or Edge install. Only synthetic data is used.
const {chromium}=require('playwright-core')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const assert=require('node:assert/strict')
const fs=require('node:fs')
const dest=process.env.CHECK_DIR || 'build/browser-test'
const lang=process.env.LANG_UI||'en',size=process.env.SIZE||'1080'
const engine=process.env.ENGINE||'chrome'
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
    if(process.env.AUDIO)await page.setInputFiles('#music',process.env.AUDIO)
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
    await (await link).saveAs(path.join(dest,'report.mp4'))
    await page.screenshot({path:path.join(dest,'render.png')})
    assert.equal(errors.length,0)
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
