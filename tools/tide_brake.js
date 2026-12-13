// Brake the moving carriage at each illuminated notch. Progress is local to
// the console until the last catch, which commits the existing station action.
let brake=null,misses=0,catches=0,assisted=false;
function beginBrake(i){
 const tutorial=deck===0&&i===3;
 const manual=deck===2&&i===2;
 if(!tutorial&&!manual)return false;
 const help=tutorial?!!(state&GALLERY):!!(state&64);
 brake={i,targets:tutorial?[.5]:[.32,.7,.46],step:0,phase:0,
  radius:help?.22:tutorial?.17:.125,speed:tutorial?.48:.64,help};
 keys.clear();
 $('brake').hidden=false;
 $('stations').hidden=true;
 $('msg').textContent=tutorial?
  'Catch the sliding panel inside the striped band.': 'Stop the carriage at three notches. A miss keeps earlier catches.';
 updateBrake(0);
 return true;
}
function closeBrake(){
 brake=null;
 $('brake').hidden=true;
 $('stations').hidden=false;
 keys.clear();
}
function updateBrake(dt){
 const b=brake;
 b.phase=(b.phase+b.speed*dt)%2;
 const goal=b.targets[b.step];
 b.position=1-Math.abs(1-b.phase);
 b.ready=Math.abs(b.position-goal)<=b.radius;
 if($('needle').style){
  $('needle').style.left=b.position*100+'%';
  $('band').style.left=(goal-b.radius)*100+'%';
  $('band').style.width=b.radius*200+'%';
 }
 $('beat').textContent=(deck?'Carriage brake':'Panel latch')+'   '+(b.step+1)+' / '+b.targets.length+
   (b.help?'   ·   Wider catch':'');
 $('act').textContent=b.ready?'Catch now · E':'Catch · E';
 $('act').className=b.ready?'ready':'waiting';
}
function catchBrake(auto=false){
 if(!brake)return;
 if(auto)assisted=true;
 else if(!brake.ready){
  ++misses;
  $('msg').textContent='Missed. Wait for the line to cross the stripes and press again.';
  return;
 }else ++catches;
 if(!auto&&++brake.step<brake.targets.length){
  $('msg').textContent='Locked. Watch for the next band.';
  updateBrake(0);return;
 }
 const id=brake.i;
 closeBrake();use(id);
}
function cancelBrake(){
 if(!brake)return;
 closeBrake();refresh();$('msg').textContent='Released. You can return to this console.';
}
function shiftReport(){
 // Only inspect exchange actions between the lift and final departure.
 const exchange=actions.slice(actions.lastIndexOf(5,actions.length-2)+1,-1);
 const crossing=state&CREW?'Staff held the car':exchange.includes(2)?'Manual return':'Ledger clearance';
 return [crossing, state&GALLERY?'Upper gallery open':'Laundry landing',
  assisted?'Timing assist used':catches+' catches',misses+' missed', 'Receipt 09:00 → 00:11'].join('  ·  ');
}
