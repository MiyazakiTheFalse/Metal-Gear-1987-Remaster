// The same plan coordinates drive decoration, collision and keyboard destinations.
function metal(a,b,w,h,high,gate){
 const rim=gate?'#ffbc71':high?'#96b4b0':'#a1a495';
 const face=gate?'#78472c':high?'#456467':'#696e5f';
 rect(a+15,b+33,w+16,h+15,'#020f16aa');
 rect(a,b+14,w,h,'#14252b');
 rect(a,b,w,h,rim);
 rect(a,b+3,w-9,h-11,face);
 if(gate){
  for(let j=-h/2+24;j<h/2-12;j+=43)line(a-w/2+6,b+j-12,a+w/2-6,b+j+12,rim,13);
  return;
 }
 const upright=h>w, length=Math.max(w,h),span=Math.min(w,h);
 g.save();g.translate(a,b);
 if(upright)g.rotate(Math.PI/2);
 for(let t=-length/2+30;t<length/2-14;t+=145){
  rect(t,0,11,span-10,'#13283288');
  for(const s of [-1,1])dot(t,s*(span/2-14),5,'#bdd6c7');
 }
 if(span>84){
  rect(0,0,length*.75,span*.54,'#203238');
  for(let t=-length*.34;t<length*.36;t+=21)rect(t,0,9,span*.47,face);
 }
 g.restore();
}
function deckSurface(){
 const base=['#1c3035','#142c33','#302f2d'][deck];
 rect(3500,0,4200,2400,base);
 for(let a=1400;a<5600;a+=200)for(let b=-1200;b<1200;b+=200){
  const t=(a*13+b*7)%137;
  rect(a+100,b+100,196,196,t<69?'#d3e5da09':'#00000012');
  dot(a+16,b+16,4,'#ccfff51e');
 }
 for(const [a,b] of posts){
  for(let r=300;r>50;r-=30)dot(a,b,r,'#ffffdf04');
 }
}
function marker(){
 const r=cv.clientWidth<650?92:68;
 dot(x,y,r+12,'#081417');dot(x,y,r,'#ecfff8');dot(x,y,r*.72,'#1d957b');
 g.save();g.translate(x,y);g.rotate(heading);
 for(const s of [-1,1])line(-r*.24,s*r*.38,r*.3,0,'#fff',r*.18);
 g.restore();
}
let heading=0,stationKey='';
function stations(){
 const nav=$('stations');
 if(!nav.replaceChildren)return;
 const key=[deck,state,done,full].join('/');
 if(key===stationKey)return;
 stationKey=key;
 nav.replaceChildren();
 if(done)return;
 posts.forEach(([a,b,m,bit,needs,title],i)=>{
  const button=document.createElement('button');
  button.textContent=names[i].replace(/ +/g,' ');
  button.setAttribute('aria-label','Approach '+title);
  button.style.borderLeftColor=palette[m-1];
  button.disabled=!!(bit&state);
  button.onclick=()=>walk(a,b);
  nav.append(button);
 });
}

// Store only completed actions. Never trust external coordinates or gate bits.
const saveKey='tideworks.route.3';
let actions=[];
function readRoute(){
 try{
  const list=JSON.parse(localStorage.getItem(saveKey));
  if(!Array.isArray(list)||!list.length||list.length>19)return null;
  let flags=0,index=0;
  for(const id of list){
   if(!Number.isInteger(id))return null;
   const p=decks[index].posts[id];
   if(!p)return null;
   if(index===1&&(flags&52)&&(p[4]&QUAY))flags|=QUAY;
   if(flags&p[3]||(flags&p[4])!==p[4])return null;
   flags|=p[3];
   if(!p[3]){
    if(++index>2)return null;
    if(index===1)flags|=2;
    if(index===2&&flags&CREW)flags|=RELEASE;
   }
  }
  return {list,index,flags};
 }catch{return null}
}
function checkpoint(id){
 if(!full)return;
 actions.push(id);
 try{
  if(done)localStorage.removeItem(saveKey);
  else localStorage.setItem(saveKey,JSON.stringify(actions));
  $('resume').hidden=done;
 }catch{/* Some offline browsers disallow persistent storage. */}
}
function resume(){
 const saved=readRoute();
 if(!saved){$('resume').hidden=true;return}
 $('mode').value='full';start();
 actions=saved.list;state=saved.flags;enter(saved.index);
 $('msg').textContent='Restored at deck entrance. Previous choices are intact. Distance and time restart here.';
 refresh();
}
let cachedPlan,planKey='';
function backdrop(){
 if(!document.createElement){paintPlan();return}
 const id=[state,deck,full].join('/');
 if(planKey!==id){
  if(!cachedPlan)cachedPlan=document.createElement('canvas');
  cachedPlan.width=cv.width;cachedPlan.height=cv.height;
  const screen=g;
  try{
   g=cachedPlan.getContext('2d');
   g.scale(.5,.5);g.translate(-1400,1200);paintPlan();
  }finally{g=screen}
  planKey=id;
 }
 g.drawImage(cachedPlan,1400,-1200,4200,2400);
}
