// Drift's fill editor edits v1 layers in place. A gesture contributes one undo entry.
const fillPresets=[
 ['Prism',{mode:2,angle:112,stops:[[0,'#9841ee',100],[49,'#3368f4',100],[100,'#10dfc4',100]]}],
 ['Daybreak',{mode:2,angle:115,stops:[[0,'#fe4597',100],[52,'#ff7538',100],[100,'#ffe669',100]]}],
 ['Blue hour',{mode:2,angle:138,stops:[[0,'#081a42',100],[100,'#8654ed',100]]}],
 ['Lagoon',{mode:2,angle:95,stops:[[0,'#019e73',100],[100,'#2fe0fc',100]]}],
 ['Iris mist',{mode:3,x:28,y:22,radius:90,stops:[[0,'#b096ff',86],[52,'#5697fa',47],[100,'#47ead6',0]]}]
]
const fills=[],historyFill=[]
let selectedStop=0,frame=0
function updateSoon(){
 if(!frame)frame=requestAnimationFrame(()=>{frame=0;update()})
}
function cancelPreview(){
 cancelAnimationFrame(frame);frame=0;clearTimeout(timer)
}
function checkpoint(){
 const prev={scope,selectedStop,layers:clone(draft.layers),dirty}
 historyFill.push(prev)
 if(historyFill.length>32)historyFill.shift()
 if($('undoFill'))$('undoFill').disabled=false
}
function rewind(){
 const prev=historyFill.pop()
 if(!prev)return
 cancelPreview();draft.layers=prev.layers
 scope=prev.scope;selectedStop=prev.selectedStop;dirty=prev.dirty
 edit();update(false);$('undoFill')?.focus({preventScroll:true})
}
function gesture(input,save){
 let held=false
 input.addEventListener('input',()=>{if(!held)save();held=true})
 for(const event of ['blur','change','pointercancel'])input.addEventListener(event,()=>held=false)
}
function readFill([name,layer]){
 requireValid(typeof name==='string'&&name.trim()&&name.length<=40&&[2,3].includes(layer.mode))
 const sample=clone(built[0]);sample.layers[14]=layer;validate(sample)
 return [name,fillData(layer)]
}
function fillData(l){
 const {material,opacity,blur,...fill}=l
 return clone(fill)
}
function rgba(c,a){return c+clamp(a*2.55,255).toString(16).padStart(2,'0')}
function ramp(stops){
 return 'linear-gradient(90deg,'+stops.map(([p,c,a])=>rgba(c,a)+' '+p+'%').join(',')+')'
}
// Stops use integer percentages. Keep legacy coincident stops intact until moved.
function sampleStop(stops,x){
 let j=stops.findIndex(s=>s[0]>x)
 if(j<=0)return [x,...stops[j===0?0:stops.length-1].slice(1)]
 const [a,c,u]=stops[j-1],[b,d,v]=stops[j],q=(x-a)/(b-a)
 return [x,mix(c,d,q),clamp(u+(v-u)*q)]
}
function freePosition(stops,x,except){
 const used=new Set(stops.filter(s=>s!==except).map(s=>s[0]))
 for(let n=0;n<=100;n++)for(const k of [x+n,x-n])if(k>=0&&k<=100&&!used.has(k))return k
}
function midpoint(stops){
 const ends=[0,...stops.map(s=>s[0]),100]
 let gap=-1,x=0
 for(let i=1;i<ends.length;i++)if(ends[i]-ends[i-1]>gap){gap=ends[i]-ends[i-1];x=Math.round(ends[i-1]+gap/2)}
 return x
}
function stopPicker(l,s){
 const previous=s.slice()
 pick('Stop colour',s[1],s[2],previous[1],(v,a)=>{s[1]=v;s[2]=a},true)
}
function gradientEditor(e,l){
 const box=node('div',e);box.className='fillBox'
 const top=node('div',box);top.className='row'
 const title=node('b',top,'Gradient'), undo=btn(top,'Undo',rewind)
 title.style.flex='1';undo.id='undoFill';undo.disabled=!historyFill.length
 btn(top,'Reset',()=>{checkpoint();draft.layers[scope]=fillData(original.layers[scope]);for(const key of ['material','opacity','blur'])if(l[key]!=null)draft.layers[scope][key]=l[key];selectedStop=0;edit();update()})
 const stops=l.stops
 selectedStop=clamp(selectedStop,stops.length-1)
 let current=stops[selectedStop]
 const preview=node('div',box);preview.id='fillPreview';preview.style.background=background(draft,l)
 const track=node('div',box);track.id='strip';track.role='group';track.ariaLabel='Gradient stops'
 const strip=node('div',track);strip.className='pattern'
 const line=node('div',strip),pins=new Map()
 const tools=node('div',box);tools.className='row'
 const add=btn(tools,'+ Add stop',()=>insert(midpoint(stops)))
 const reverse=btn(tools,'Reverse',()=>{
   checkpoint();for(const s of stops)s[0]=100-s[0];stops.reverse()
   selectedStop=stops.indexOf(current);edit();update();focusPin()
 })
 const remove=btn(tools,'Remove',()=>drop(current))
 add.disabled=stops.length>=12;remove.disabled=stops.length<=2
 const inspector=node('div',box);inspector.className='inspect'
 const colour=colorButton(inspector,current[1],()=>stopPicker(l,current))
 const index=node('button',inspector)
 index.title='Select next stop';index.onclick=()=>selectStop(stops[(selectedStop+1)%stops.length],true)
 const position=node('input',label(inspector,'Position %'))
 Object.assign(position,{type:'number',min:0,max:100,step:1})
 const opacity=label(box,'Stop opacity'),alpha=node('input',opacity),percent=node('output',opacity)
 Object.assign(alpha,{type:'range',min:0,max:100})
 gesture(alpha,checkpoint)
 alpha.oninput=()=>{current[2]=+alpha.value;paint();updateSoon()}
 position.onchange=()=>{if(position.value!==''&&position.checkValidity())move(current,+position.value,true);paint()}
 function focusPin(){document.querySelector('#strip .selectedStop')?.focus({preventScroll:true})}
 function selectStop(s,focus=false){
   current=s;selectedStop=stops.indexOf(s);paint()
   if(focus)focusPin()
 }
 function insert(x){
   if(stops.length>=12)return
   const s=sampleStop(stops,freePosition(stops,x))
   checkpoint();stops.push(s);stops.sort((a,b)=>a[0]-b[0]);selectedStop=stops.indexOf(s)
   edit();update();focusPin()
 }
 function drop(s){
   if(stops.length<=2)return
   checkpoint();const i=stops.indexOf(s);stops.splice(i,1);selectedStop=Math.max(0,i-1)
   edit();update();focusPin()
 }
 function move(s,x,record){
   if(x===s[0])return
   const n=freePosition(stops,x,s)
   if(n===s[0])return
   if(record)checkpoint()
   s[0]=n;stops.sort((a,b)=>a[0]-b[0]);selectStop(s);updateSoon()
 }
 function coordinate(ev){
   const r=track.getBoundingClientRect()
   return clamp((ev.clientX-r.left)*100/r.width)
 }
 track.onclick=ev=>{if(!ev.target.closest('button')&&ev.detail<=1)insert(coordinate(ev))}
 for(const s of stops){
   const pin=btn(track,'',()=>selectStop(s))
   pins.set(s,pin);pin.className='pin';pin.setAttribute('role','slider')
   pin.setAttribute('aria-valuemin','0');pin.setAttribute('aria-valuemax','100')
   let drag
   pin.onfocus=()=>selectStop(s)
   pin.onpointerdown=ev=>{
     if(ev.button!==0)return
     selectStop(s);pin.setPointerCapture(ev.pointerId);drag={x:ev.clientX,record:true,offset:coordinate(ev)-s[0]}
   }
   pin.onpointermove=ev=>{
     if(!drag||!pin.hasPointerCapture(ev.pointerId)||drag.record&&Math.abs(ev.clientX-drag.x)<2)return
     const last=s[0];move(s,clamp(coordinate(ev)-drag.offset),drag.record);if(last!==s[0])drag.record=false
   }
   pin.onlostpointercapture=()=>drag=null
   pin.ondblclick=()=>stopPicker(l,s)
   pin.onkeydown=ev=>{
     const key=ev.key
     if(key==='Enter'||key===' ')stopPicker(l,s)
     else if(key==='Delete'||key==='Backspace')drop(s)
     else if(key==='Home'||key==='End')move(s,key==='Home'?0:100,true)
     else if(['ArrowLeft','ArrowRight','ArrowUp','ArrowDown'].includes(key)){
       const step=key==='ArrowLeft'||key==='ArrowDown'?-1:1
       let x=s[0]+step*(ev.shiftKey?10:1)
       while(x>=0&&x<=100&&stops.some(p=>p!==s&&p[0]===x))x+=step
       if(x>=0&&x<=100)move(s,x,true)
     }else return
     ev.preventDefault();ev.stopPropagation()
   }
 }
 function paint(){
   line.style.background=ramp(stops)
   index.textContent=(selectedStop+1)+' / '+stops.length
   colour.style.background=current[1];colour.title=current[1];colour.ariaLabel='Edit stop '+(selectedStop+1)+' colour'
   position.value=current[0];alpha.value=current[2];percent.value=current[2]+'%'
   stops.forEach((s,i)=>{
     const pin=pins.get(s);pin.style.left=s[0]+'%';pin.style.setProperty('--pin',s[1])
     pin.classList.toggle('selectedStop',s===current);pin.title=s[1]+' · '+s[0]+'% · Double-click to edit'
     pin.ariaLabel='Stop '+(i+1);pin.setAttribute('aria-valuenow',s[0]);pin.setAttribute('aria-valuetext',s[0]+'%, '+s[1]+', opacity '+s[2]+'%')
   })
 }
 paint()
 node('small',box,'Click the strip to add. Drag or use arrows to move. Double-click or press Enter to edit.')
 const angles=l.mode===2?[['angle','Angle',90,360]]:[['x','Centre X',50,100],['y','Centre Y',50,100],['radius','Radius',70,200]]
 for(const [k,n,v,max] of angles)range(box,n,l[k]??v,k==='radius'?1:0,max,x=>{l[k]=x;if(k==='angle')for(const b of box.querySelectorAll('[data-angle]'))b.classList.toggle('active',+b.dataset.angle===x)})
 if(l.mode===2){
   const dirs=node('div',box);dirs.className='row'
   for(const [n,d] of [['↑',0],['↗',45],['→',90],['↘',135],['↓',180],['←',270]]){
     const b=btn(dirs,n,()=>{checkpoint();l.angle=d;edit();update()});b.dataset.angle=d;b.ariaLabel='Set angle to '+d+' degrees'
     b.classList.toggle('active',(l.angle??90)===d)
   }
 }
 const save=node('div',box);save.className='row';const input=node('input',save)
 Object.assign(input,{placeholder:'Preset name',maxLength:40,ariaLabel:'Gradient preset name'})
 input.style.flex='1'
 const store=btn(save,'Save preset',()=>{
   const n=input.value.trim()
   if(!n||[...fillPresets,...fills].some(([key])=>key===n)){input.setCustomValidity('Choose a unique name');input.reportValidity();return}
   fills.push([n,fillData(l)]);collectionDirty=true;edit();update(false)
 })
 input.oninput=()=>input.setCustomValidity('')
 store.disabled=fills.length>=24
}
function pick(title,color,alpha,base,done,isStop=false){
 const dialog=$('picker'),sv=$('sv'),history=[],old=color,oldAlpha=alpha,wasDirty=dirty
 const prior=clone(draft),kept=saved.slice(),recentBefore=recent.slice()
 let [h,s,v]=components(color),finished=false
 $('pickerTitle').textContent=title
 $('opacityTitle').textContent=isStop?'Opacity':'Mix with base'
 $('previous').style.background=rgba(color,alpha)
 const fields=[]
 $('numbers').replaceChildren()
 for(const [i,k] of ['RGB','HSV','HSL'].entries()){
  const row=node('div',$('numbers'));row.className='row';node('span',row,k)
  const entries=fields[i]=[]
  for(let j=0;j<3;j++){
   const input=node('input',row);entries.push(input)
   Object.assign(input,{type:'number',min:0,max:!i?255:j?100:360,ariaLabel:k+' '+k[j]})
   input.onchange=()=>{
    if(entries.some(e=>e.value===''||!e.checkValidity())){show();return}
    let [a,b,c]=entries.map(x=>+x.value)
    if(i===2){const l=c;c=l+b*Math.min(l,100-l)/100;b=c?200*(1-l/c):0}
    saveStep()
    if(i){h=a;s=b;v=c;fromHSV()}else set(hex([a,b,c]))
   }
  }
 }
 function saveStep(){
  history.push([color,alpha,h,s,v]);if(history.length>40)history.shift();$('undo').disabled=false
 }
 function show(){
  $('current').style.background=isStop?rgba(color,alpha):mix(base,color,alpha/100)
  $('alpha').value=alpha;$('alphaValue').value=alpha+'%';$('alpha').style.setProperty('--tint',color)
  $('native').value=color;$('hex').value=alpha===100?color:rgba(color,alpha)
  $('hex').setCustomValidity('')
  sv.style.backgroundColor='hsl('+h+' 100% 50%)'
  $('cursor').style.left=s+'%';$('cursor').style.top=(100-v)+'%'
  $('hue').value=h;$('degrees').value=Math.round(h)+'°'
  const values=components(color)
  ;[rgb(color),[h,s,v],[h,values[3],values[4]]].forEach((group,i)=>group.forEach((n,j)=>fields[i][j].value=Math.round(n)))
  $('undo').disabled=!history.length
 }
 function preview(){
  show();if(!isStop)draft.colors=prior.colors.slice();done(color,alpha);updateSoon()
 }
 function fromHSV(){color=hsv(h,s,v);preview()}
 function set(c,a=alpha){
  if(!valid(c))return
  color=c;alpha=a;const next=components(c)
  if(next[1])h=next[0];s=next[1];v=next[2];preview()
 }
 function parseColor(value){
  const m=value.trim().match(/^#?([a-f0-9]{6})([a-f0-9]{2})?$/i)
  if(!m){$('hex').setCustomValidity('Enter six or eight hexadecimal digits');$('hex').reportValidity();return}
  saveStep();set('#'+m[1],m[2]?Math.round(parseInt(m[2],16)/2.55):alpha)
 }
 function point(ev){
  const r=sv.getBoundingClientRect()
  s=clamp(100*(ev.clientX-r.left)/r.width);v=clamp(100*(r.bottom-ev.clientY)/r.height);fromHSV()
 }
 sv.onpointerdown=ev=>{if(ev.button===0){sv.setPointerCapture(ev.pointerId);saveStep();point(ev)}}
 sv.onpointermove=ev=>{if(sv.hasPointerCapture(ev.pointerId))point(ev)}
 sv.onkeydown=ev=>{
  if(!['ArrowLeft','ArrowRight','ArrowDown','ArrowUp'].includes(ev.key))return
  ev.preventDefault();saveStep()
  const d=(ev.shiftKey?10:1)*(['ArrowLeft','ArrowDown'].includes(ev.key)?-1:1)
  if(['ArrowLeft','ArrowRight'].includes(ev.key))s=clamp(s+d);else v=clamp(v+d)
  fromHSV()
 }
 for(const id of ['hue','alpha','native']){
  const input=$(id);let held=false
  input.onblur=input.onchange=()=>held=false
  input.oninput=()=>{
   if(!held)saveStep();held=true
   if(id==='hue'){h=+input.value;fromHSV()}
   else if(id==='native')set(input.value)
   else{alpha=+input.value;preview()}
  }
 }
 $('hex').oninput=()=>$('hex').setCustomValidity('')
 $('hex').onchange=()=>parseColor($('hex').value)
 $('eye').onclick=async()=>{try{const c=await new EyeDropper().open();if(!finished){saveStep();set(c.sRGBHex)}}catch{if(!window.EyeDropper&&!finished)$('native').click()}}
 $('copy').onclick=async()=>{try{await navigator.clipboard.writeText($('hex').value)}catch{$('hex').select();document.execCommand('copy')}}
 $('paste').onclick=async()=>{try{const c=await navigator.clipboard.readText();if(!finished)parseColor(c)}catch{$('hex').select()}}
 function swatches(){
  $('swatches').replaceChildren()
  for(const [name,list] of [['Saved',kept],['Recent',recentBefore]]){
   if(!list.length)continue
   const row=node('div',$('swatches'));row.className='row';node('small',row,name)
   for(const c of list)colorButton(row,c,()=>{saveStep();set(c.slice(0,7),c.length===9?Math.round(parseInt(c.slice(7),16)/2.55):100)})
  }
 }
 $('keep').onclick=()=>{remember(kept,alpha===100?color:rgba(color,alpha));swatches()}
 $('undo').onclick=()=>{if(history.length){[color,alpha,h,s,v]=history.pop();preview()}}
 $('resetColor').onclick=()=>{saveStep();set(isStop?old:base,isStop?oldAlpha:100)}
 $('previous').onclick=()=>{saveStep();set(old,oldAlpha)}
 function finish(accept){
  if(finished)return
  if(accept&&!$('hex').reportValidity())return
  finished=true;cancelPreview()
  if(accept){
   if(isStop){
    historyFill.push({scope,selectedStop,layers:prior.layers,dirty:wasDirty})
    if(historyFill.length>32)historyFill.shift()
   }
   saved.splice(0,saved.length,...kept);remember(recent,alpha===100?color:rgba(color,alpha));collectionDirty=true
  }else{draft=prior;dirty=wasDirty}
  dialog.close();edit();update(accept)
  if(isStop)document.querySelector('.selectedStop')?.focus({preventScroll:true})
 }
 $('discard').onclick=()=>finish(false);dialog.oncancel=e=>{e.preventDefault();finish(false)}
 $('accept').onclick=()=>finish(true)
 dialog.onkeydown=ev=>{if(ev.ctrlKey&&ev.key.toLowerCase()==='z'){ev.preventDefault();$('undo').click()}}
 show();swatches();dialog.showModal();dialog.scrollTop=0;sv.focus({preventScroll:true})
}
