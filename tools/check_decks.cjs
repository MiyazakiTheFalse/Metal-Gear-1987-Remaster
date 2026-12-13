// Execute the shipped inline script with a minimal canvas adapter, without a browser.
const vm=require('node:vm'),assert=require('node:assert/strict'),fs=require('node:fs');
const html=fs.readFileSync(__dirname+'/../docs/Tideworks.html','utf8');
const source=html.split('<script>')[1].split('</script>')[0];
const noop=()=>{},ctx=new Proxy({},{get:()=>noop});
for(const width of [390,1300]){
 const nodes={},canvas={clientWidth:width,getContext:()=>ctx,addEventListener:(k,v)=>canvas[k]=v,
  getBoundingClientRect:()=>({left:0,top:0,width,height:700}),focus:noop};
 const env=vm.createContext({document:{querySelector:()=>canvas,getElementById:id=>nodes[id]??={value:'full'}},
  requestAnimationFrame:noop,performance,addEventListener:noop});
 const run=s=>vm.runInContext(s,env);
 run(source);
 function visit(i){
  const [a,b]=run('posts['+i+']');
  canvas.pointerdown({clientX:Math.round((a-1400)*width/4200),clientY:Math.round((b+1200)*700/2400)});
  run('for(let j=0;j<2400&&path.length;j++)tick(1/60);draw()');
  assert.equal(run('active'),i,JSON.stringify(run('[deck,x,y,names['+i+'],active]')));
  nodes.act.onclick();
  if(run('brake!==null')){
   const before=run('state');
   nodes.act.onclick();
   assert.equal(run('state'),before);
   run('while(brake){while(!brake.ready)tick(1/60);use()}');
  }
 }
 for(const [entry,hall,end,route] of [
  [[1,3,4,5],[0,5],[0,1,2,3,4,5],'North I'],
  [[1,3,4,5],[0,4,5],[1,2,3,4,5],'North I'],
  [[0,1,2,3,4,5],[3,4,5],[0,3,4,5],'Centre III'],
  [[1,3,4,5],[2,1,6,2,5],[3,4,5],'South II'],
  [[1,3,4,5],[3,1,2,4,5],[0,3,4,5],'South II']]){
  nodes.reset.onclick();assert.equal(run('state'),0);
  entry.forEach(visit);assert.equal(run('deck'),1);
  hall.forEach(visit);assert.equal(run('deck'),2);
  end.forEach(visit);assert(run('done'));assert.equal(run('visited'),route);
  const result=run('shiftReport()');
  assert(result.includes(hall.includes(6)?'Staff held':end.includes(2)?'Manual return':'Ledger clearance'),result);
  assert.equal(run('catches'),route==='North I'?4:1);
  console.log(width,route,Math.round(run('distance')/100),'m');
 }
 for(const [mode,order] of [['0',[0,5]],['0',[1,2,5]],['1',[3,5]]]){
  nodes.mode.value=mode;nodes.reset.onclick();order.forEach(visit);assert(run('done'));
 }
}
