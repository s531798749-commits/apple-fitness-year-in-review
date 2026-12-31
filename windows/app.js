'use strict'
const motionParts=[]
const el=s=>document.getElementById(s)
const video=document.querySelector('video'),canvas=document.querySelector('canvas')
let language='zh',report,example=false,busy=false,signal,output,reportURL,assets
const local=(zh,en)=>language==='en'?en:zh
const name=()=> 'Apple-Fitness-'+report.year+'-'+language+(example?'-Demo':'')
const translations=[...document.querySelectorAll('[data-en]')].map(e=>[e,e.textContent,e.dataset.en])
function status(s,error=false){
  el('status').textContent=s
  el('status').dataset.error=String(error)
}
function reset(){
  video.pause();video.hidden=true;video.removeAttribute('src');video.load()
  canvas.hidden=true;el('cover').hidden=false
  if(output)URL.revokeObjectURL(output)
  output=null;el('save').hidden=true;el('save').removeAttribute('href')
}
function lock(state,cancel=false){
  busy=state
  for(const id of ['zh','en','file','sample','size','music','clear'])el(id).disabled=busy
  el('render').disabled=busy||!report
  el('progress').hidden=!busy
  el('cancel').hidden=!cancel;el('sample').hidden=cancel
  el('progress').value=0
}
function refresh(){
  reset();lock(false)
  el('details').hidden=!report
  el('clear').hidden=!el('music').files.length
  el('summary').textContent=''
  if(reportURL)URL.revokeObjectURL(reportURL)
  el('report').removeAttribute('href')
  if(!report){status(local('选择健康文件，或先用模拟数据试做。','Choose a Health file or try the sample.'));return}
  const text=FitnessSummary(report,language)
  el('summary').textContent=text
  reportURL=URL.createObjectURL(new Blob(['\uFEFF'+text],{type:'text/plain;charset=utf-8'}))
  el('report').href=reportURL;el('report').download=name()+'.txt'
  status((example?local('模拟数据 · ','Sample · '):'')+report.year+' · '+report.sessions+local(' 次训练 · ',' workouts · ')+report.active+local(' 天',' days'))
}
function translate(lang){
  language=lang
  document.documentElement.lang=lang==='en'?'en':'zh-CN'
  for(const [tag,zh,en] of translations)tag.textContent=local(zh,en)
  for(const l of ['en','zh'])el(l).setAttribute('aria-pressed',String(lang===l))
  if(example)el('fileName').textContent=local('虚构示例 · 2025','Fictional sample · 2025')
  else if(el('file').files.length)el('fileName').textContent=el('file').files[0].name
  if(el('music').files.length)el('musicName').textContent=el('music').files[0].name
  refresh()
}
for(const l of ['en','zh'])el(l).onclick=()=>translate(l)
el('file').onchange=async()=>{
  const file=el('file').files[0]
  example=false;report=null
  translate(language)
  if(!file)return
  lock(true)
  try{
    status(local('读取健康记录…','Reading export…'))
    report=await FitnessHealth.parseHealth(file,0,p=>{
      el('progress').value=p
      status(local('读取健康记录 ','Reading export ')+Math.floor(100*p)+'%')
    })
    refresh()
  }catch(e){
    el('file').value='';translate(language)
    status(local('无法读取，请重新选择完整的 Apple 健康 ZIP 或主 XML。','Use the original Apple Health ZIP or HealthData XML with records for this year.'),true)
  }finally{lock(false)}
}
el('sample').onclick=()=>{
  el('file').value='';el('music').value=''
  example=true;report=demoYear;translate(language)
}
el('music').onchange=()=>translate(language)
el('clear').onclick=()=>{el('music').value='';translate(language)}
el('size').onchange=refresh
el('cancel').onclick=()=>signal?.abort()
async function loadAssets(){
  for(const part of motionTracks.parts){
    await new Promise((ok,fail)=>{
      const script=document.createElement('script')
      script.onload=ok;script.onerror=()=>fail(Error('assets'))
      script.src='windows/media/'+part;document.head.append(script)
    })
  }
}
el('render').onclick=async()=>{
  if(busy||!report)return
  reset();lock(true,true)
  signal=new AbortController()
  const width=Number(el('size').value)
  status(local('正在准备动画和音频…','Preparing motion and audio…'))
  try{
    assets ||= loadAssets()
    await assets
    el('cover').hidden=true;canvas.hidden=false
    const blob=await FitnessVideo.render({report,lang:language,width,file:el('music').files[0],signal:signal.signal,canvas,
      progress:p=>{el('progress').value=p;status(local('正在生成 ','Rendering ')+Math.floor(p*100)+'%')}})
    output=URL.createObjectURL(blob);video.src=output;video.hidden=false;canvas.hidden=true
    el('save').href=output;el('save').download=name()+'-'+(width===1080?'1080p':'4K')+'.mp4';el('save').hidden=false
    status(local('已生成，请点击保存视频。','Ready. Select Save video to keep the MP4.'))
  }catch(e){
    reset()
    if(signal.signal.aborted){status(local('已取消。','Cancelled.'));return}
    const errors={
      assets:local('动画文件不完整，请完整解压项目再试。','Extract the entire project, including windows/media.'),
      audio:local('音轨无法解码或浏览器不支持 AAC。请换音源或移除配乐。','Audio decoding or AAC encoding failed. Try another track or remove audio.'),
      codec:local('此环境缺少对应编码器。请使用最新版 Edge 或 Chrome，选择 1080p。','Use a recent Edge or Chrome with H.264 encoding and select 1080p.')
    }
    status(errors[e.message]||local('生成失败，请改用 1080p，检查浏览器视频编码支持。','Rendering failed. Try 1080p and check H.264 codec support.'),true)
    console.error(e.name,e.message)
  }finally{lock(false)}
}
translate('zh')
