// Original layout study. Units and rectangle convention match Tideworks.h.
// West and east deck geometry is browser-only. The middle deck is generated.
const TAG=1, QUAY=128, GALLERY=256, ADMIT=512, PANEL=1024, HANDOFF=2048,
      CREW=4096, DESK=8192, RELEASE=16384, BAG=32768, RECEIPT=65536;
const wall=(x,y,w,d,key=0)=>[x,y,w,d,320,key];
const post=(x,y,marks,bit,needs,name,result,denied='')=>
 [x,y,marks,bit,needs,name,result,denied];
const bulkhead=(x,key)=>[wall(x,-680,60,1040),wall(x,680,60,1040),wall(x,0,60,320,key)];
const decks=[
 {title:'Transfer court',start:[1650,300],labels:['GALLERY','ENTRY','TAG','PANEL','HANDOVER','INTAKE'],
  blocks:[
    wall(2050,-200,160,1130),wall(2110,760,950,120),
    ...bulkhead(2660,ADMIT),wall(3100,-400,480,120),wall(3490,210,100,810),
    ...bulkhead(3870,PANEL),wall(4350,-180,110,970),wall(5120,390,920,100),
    wall(4940,-850,260,270),wall(4450,930,480,150)],
  posts:[
    post(2450,-940,1,GALLERY,0,'Unlatch upper gallery','The trolley can take the upper landing.'),
    post(2390,200,2,ADMIT,0,'Check belongings','Basket sent to dispatch. Inspect the loose panel beyond the screen.'),
    post(2980,-860,3,TAG,ADMIT,'Copy service tag','Three bars. Keep this for the centre desk.'),
    post(3690,-640,2,PANEL,ADMIT,'Move panel','The landing is open. Meet the attendant.'),
    post(5300,-610,4,HANDOFF,PANEL,'Hand over passenger','Passenger transferred.'),
    post(5230,890,5,0,HANDOFF,'Enter intake','Look for the numbered return lanes.','Meet the attendant on the landing first.')]},
 {title:'Pump hall',start:[1600,0],labels:['I   RELAY','II   VENT','II   WHEEL','III   OVERRIDE','LOG','LIFT','STAIR'],
  blocks:annex.blocks,posts:[...annex.posts,
    post(2910,1080,2,CREW,8,'Open staff stair','The late shift will hold the outbound car.','Vent line II first.')]},
 {title:'Freight exchange',start:[1660,0],labels:['LEDGER','DISPATCH','RETURN','BASKET','RECEIPT','OUTBOUND'],
  blocks:[wall(2160,-240,100,1250),wall(2560,760,1100,110),
    wall(2890,-540,95,820),wall(3220,240,640,95),...bulkhead(3830,RELEASE),
    wall(4290,250,100,1050),wall(4980,-400,850,110),wall(4930,400,850,110)],
  posts:[
    post(1730,-880,4,RELEASE,64,'Reconcile ledger','Six signatures accounted for. Return suspended.','Requires the quay record. Use dispatch instead.'),
    post(2620,-740,1,DESK,0,'Claim dispatch','Reset the return at the twin bars.'),
    post(3490,930,2,RELEASE,DESK,'Reset return','Freight crossing released.','Claim dispatch first.'),
    post(4350,-920,3,BAG,RELEASE,'Collect basket','Belongings restored. Read the shipping receipt.'),
    post(5020,0,4,RECEIPT,BAG,'Read receipt','Received 09:00 · Issued 00:11. The outbound car is ready.','Collect the basket first.'),
    post(5220,920,5,0,RECEIPT,'Depart','Shift complete.','Recover the basket and read the receipt first.')]}
];
let deck,blocks,posts,walls,names,full;
function enter(index){
 deck=index;
 const floor=decks[index];
 blocks=floor.blocks;
 posts=full?floor.posts:annex.posts;
 names=floor.labels;
 walls=blocks.concat(posts.map(p=>[p[0],p[1],50,50,124,0]));
 [x,y]=floor.start;
 path=[];keys.clear();arrival=-1;
 if(index===1)state|=2;
 if(index===2&&state&CREW){
  state|=RELEASE;
  $('msg').textContent='The late shift holds the crossing open. Collect the basket.';
 }
}
function guidance(){
 if(deck===0)return !(state&ADMIT)?'Check in or explore the upper gallery.':
  !(state&PANEL)?'Find the loose panel. The tag is optional.':
  !(state&HANDOFF)?'Reach the handover landing.':'Continue to intake.';
 if(deck===2)return !(state&RELEASE)?state&DESK?'Reset the return.':state&64?'Use the ledger or claim dispatch.':'Claim dispatch.':
  !(state&BAG)?'Find the basket beyond the crossing.':!(state&RECEIPT)?'Read the receipt.':'Board the outbound car.';
 return x>3920?'Call the lift at the south-east end.':state&52?'Cross an open shutter.':state&8?'Turn wheel II.':'Open a route through the pump hall.';
}
function paintDeck(){
 if(deck===1)return;
 const caption=(s,a,b)=>label(s,a,b,66,'#7c999b');
 if(deck===0){
  caption('01  COURT',1820,1050);caption('02  LOCKERS',3230,1020);caption('03  LANDING',4670,-1030);
 }else{
  caption('05  SORTING',2240,1060);caption('06  EXCHANGE',4750,1100);
 }
 for(const a of deck===0?[2660,3870]:[3830])
  for(let i=-1;i<=1;i++) for(const j of [-1,1])line(a+i*105-34,42*j,a+i*105,0,'#efbb78',14);
}

// Draw original plan symbols at the same world anchors as the interaction areas.
function fixture(i,a,b,col){
 const symbol=names[i].split(/ +/).pop(), ink='#0c1a20';
 g.save();g.translate(a,b);
 const stroke=(x,y,u,v,w=10)=>line(x,y,u,v,ink,w);
 if(['VENT','WHEEL','RELAY'].includes(symbol)){
  dot(0,0,41,ink);dot(0,0,32,col);
  for(let j=0;j<3;j++){stroke(-34,0,34,0,8);g.rotate(Math.PI/3)}
  dot(0,0,13,ink);
 }else if(['LIFT','INTAKE','OUTBOUND','STAIR'].includes(symbol)){
  for(let k of [-20,14]){stroke(-32,k-16,0,k+8);stroke(0,k+8,32,k-16)}
 }else if(['LOG','RECEIPT','LEDGER','TAG'].includes(symbol)){
  rect(0,0,58,78,ink);
  for(let k of [-22,-4,14])rect(-3,k,k===14?20:36,7,col);
 }else if(symbol==='BASKET'){
  rect(0,10,76,48,ink);stroke(-31,-10,-12,-35);stroke(31,-10,12,-35);
  for(let k of [-19,0,19])rect(k,10,7,30,col)
 }else{
  const count=posts[i][2];
  for(let j=0;j<count;j++)rect((j-(count-1)*.5)*19,0,10,49,ink);
 }
 g.restore()
}
function floorArt(){
 const c=['#997652','#427b7d','#aa8058'][deck];
 for(let a=1480;a<5540;a+=100){
  rect(a,-1170,64,12,c);rect(a,1170,64,12,c)
 }
 // Recessed drains, a basket conveyor and the dispatch rail.
 for(const [a,b,len] of [[[1810,860,700],[3130,680,620],[4750,630,1060]],
 [[2630,-720,940],[3260,790,960],[4770,640,1030]],
 [[2230,530,1460],[3460,0,600],[4900,-660,1100]]][deck]){
  rect(a,b,len,94,'#0c1b20');
  for(let j=30;j<len;j+=44)rect(a-len/2+j,b,15,80,'#35484a');
  for(const s of [-1,1])rect(a,b+46*s,len,6,c);
 }
}
