// The virtual panel page the board serves at http://linkboard.local (see desk_light.ino). Made from
// firmware/tools/panel_template.html.
const char PANEL_HTML[] PROGMEM = R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Link Board (virtual panel)</title>
<style>
body{margin:0;min-height:100vh;background:#2a1d14;color:#f1dcbd;font:15px/1.4 -apple-system,system-ui,sans-serif;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:14px;padding:16px;box-sizing:border-box}
.frame{background:linear-gradient(#d9b98f,#c9a274);padding:14px;border-radius:12px;box-shadow:inset 0 0 0 4px #6b4524,0 8px 30px #0008}
canvas{display:block;width:min(86vw,72vh);height:min(86vw,72vh);background:#07080b;border-radius:4px}
.ctl{display:flex;gap:8px;flex-wrap:wrap;justify-content:center}
button{font:700 15px system-ui;border:2px solid #6b4524;background:#f1dcbd;color:#3b2413;border-radius:10px;min-height:42px;padding:0 16px;cursor:pointer}
button[aria-pressed=false]{background:#3b2413;color:#f1dcbd}
#status{font-size:13px;opacity:.8;text-align:center;max-width:36em}
</style></head><body>
<div class="frame"><canvas id="c" width="1024" height="1024" aria-label="Virtual LED panel"></canvas></div>
<div class="ctl"><button id="prev" aria-label="Previous station">&#9664; Station</button><button id="power" aria-pressed="true">On</button><button id="next" aria-label="Next station">Station &#9654;</button></div>
<div id="status">Connecting to the board…</div>
<script>
/* Draws what the 128x128 LED panels will show, from the board's live state (state.json), with the same 5x7 font,
   bullets and connection glyphs as the planned panels. The UP/DOWN buttons on the board, or the buttons here, change
   the station. */
const G={"A":[5,"0111010001100011111110001100011000100000"],"B":[5,"1111010001100011111010001100011111000000"],"C":[5,"0111010001100001000010000100010111000000"],"D":[5,"1110010010100011000110001100101110000000"],"E":[5,"1111110000100001111010000100001111100000"],"F":[5,"1111110000100001111010000100001000000000"],"G":[5,"0111010001100001011110001100010111100000"],"H":[5,"1000110001100011111110001100011000100000"],"I":[5,"0111000100001000010000100001000111000000"],"J":[5,"0011100010000100001000010100100110000000"],"K":[5,"1000110010101001100010100100101000100000"],"L":[5,"1000010000100001000010000100001111100000"],"M":[5,"1000111011101011010110001100011000100000"],"N":[5,"1000110001110011010110011100011000100000"],"O":[5,"0111010001100011000110001100010111000000"],"P":[5,"1111010001100011111010000100001000000000"],"Q":[5,"0111010001100011000110101100100110100000"],"R":[5,"1111010001100011111010100100101000100000"],"S":[5,"0111110000100000111000001000011111000000"],"T":[5,"1111100100001000010000100001000010000000"],"U":[5,"1000110001100011000110001100010111000000"],"V":[5,"1000110001100011000110001010100010000000"],"W":[5,"1000110001100011010110101101010101000000"],"X":[5,"1000110001010100010001010100011000100000"],"Y":[5,"1000110001100010101000100001000010000000"],"Z":[5,"1111100001000100010001000100001111100000"],"a":[5,"0000000000011100000101111100010111100000"],"b":[5,"1000010000101101100110001100011111000000"],"c":[5,"0000000000011101000010000100010111000000"],"d":[5,"0000100001011011001110001100010111100000"],"e":[5,"0000000000011101000111111100000111000000"],"f":[5,"0011001001010001110001000010000100000000"],"g":[5,"0000000000011111000110001011110000101110"],"h":[5,"1000010000101101100110001100011000100000"],"i":[5,"0010000000011000010000100001000111000000"],"j":[5,"0001000000001100001000010000101001001100"],"k":[5,"1000010000100101010011000101001001000000"],"l":[5,"0110000100001000010000100001000111000000"],"m":[5,"0000000000110101010110101100011000100000"],"n":[5,"0000000000101101100110001100011000100000"],"o":[5,"0000000000011101000110001100010111000000"],"p":[5,"0000000000111101000110001111101000010000"],"q":[5,"0000000000011011001110011011010000100001"],"r":[5,"0000000000101101100110000100001000000000"],"s":[5,"0000000000011101000001110000011111000000"],"t":[5,"0100001000111000100001000010010011000000"],"u":[5,"0000000000100011000110001100110110100000"],"v":[5,"0000000000100011000110001010100010000000"],"w":[5,"0000000000100011000110101101010101000000"],"x":[5,"0000000000100010101000100010101000100000"],"y":[5,"0000000000100011000110001011110000101110"],"z":[5,"0000000000111110001000100010001111100000"],"0":[5,"0111010001100011000110001100010111000000"],"1":[5,"0010001100001000010000100001000111000000"],"2":[5,"0111010001000010001000100010001111100000"],"3":[5,"1111100010001000001000001100010111000000"],"4":[5,"0001000110010101001011111000100001000000"],"5":[5,"1111110000111100000100001100010111000000"],"6":[5,"0011001000100001111010001100010111000000"],"7":[5,"1111100001000100010001000010000100000000"],"8":[5,"0111010001100010111010001100010111000000"],"9":[5,"0111010001100010111100001000100110000000"],".":[1,"00000010"],",":[2,"0000000000010110"],":":[1,"00101000"],"'":[1,"11000000"],"-":[3,"000000000111000000000000"],"+":[5,"0000000100001001111100100001000000000000"],"(":[2,"0110101010100100"],")":[2,"1001010101011000"],"/":[5,"0000100010000100010001000010001000000000"],"&":[5,"0110010010101000100010101100100110100000"]}, ICON={"streetcar":["...XXX...","....X....",".XXXXXXX.",".X.X.X.X.",".XXXXXXX.",".XXXXXXX.",".X.XXX.X.",".XXXXXXX.","..X...X.."],"ferry":["....X....","..XXXXX..","..X.X.X..","XXXXXXXXX",".XXXXXXX.","..XXXXX..",".........","XX..XX..X","..XX..XX."],"monorail":[".........",".XXXXXXX.","XX.X.X.XX","XXXXXXXXX",".XXXXXXX.","...X.X...","XXXXXXXXX","....X....","....X...."],"amtrak":[".........","XXXXXX...","X.X.X.XX.","XXXXXXXXX","XXXXXXXXX",".X.X...X.",".........","XXXXXXXXX",".X..X..X."],"bus":[".XXXXXXX.","XX.....XX","XX.....XX","XX.....XX","XXXXXXXXX","X.XXXXX.X","XXXXXXXXX",".XX...XX.",".XX...XX."],"plane":["....X....","...XXX...","...XXX...","..XXXXX..",".XX.X.XX.","XX..X..XX","....X....","...XXX...","..XX.XX.."]}, XFER={"Symphony":['ferry'],"Pioneer Square":['ferry'],"Int'l Dist/Chinatown":['N','S','streetcar','amtrak'],"Stadium":['bus'],"Capitol Hill":['streetcar'],  "Westlake":['streetcar','monorail'],"SeaTac/Airport":['plane']};
const SMALL={'1':"010110010010111",'2':"111001111100111"}, NS={N:"1000111001101011001110001",S:"0111110000011100000111110"};
const CIRCLE=["...XXX...",".XXXXXXX.",".XXXXXXX.","XXXXXXXXX","XXXXXXXXX","XXXXXXXXX",".XXXXXXX.",".XXXXXXX.","...XXX..."];
const SHORT={'Lynnwood City Center':'Lynnwood','Federal Way Downtown':'Federal Way DT','Downtown Redmond':'Redmond DT','Shoreline South/148th':'Shoreline S','Shoreline North/185th':'Shoreline N',"Int'l Dist/Chinatown":'Intl District','Univ of Washington':'UW','Bellevue Downtown':'Bellevue DT','Redmond Technology':'Redmond Tech'};
const BOTH=['Lynnwood City Center','Mountlake Terrace','Shoreline North/185th','Shoreline South/148th','Pinehurst','Northgate','Roosevelt','U District','Univ of Washington','Capitol Hill','Westlake','Symphony','Pioneer Square',"Int'l Dist/Chinatown"];
const EAST=['Judkins Park','Mercer Island','South Bellevue','East Main','Bellevue Downtown','Wilburton','Spring District','BelRed','Overlake Village','Redmond Technology','Marymoor Village','Downtown Redmond'];
const C={g:[0x3D,0xAE,0x2B],b:[0x00,0xA0,0xDF],w:[0xE9,0xF3,0xFF],a:[0xFF,0xB0,0x2E],grey:[0x40,0x48,0x58],clock:[0x2E,0x9C,0xFF],ic:[0xC8,0xD6,0xE6],sound:[0x9A,0xB6,0xD3],dim:[0x70,0x80,0x96]};
const W=128,H=128; let px;
const set=(x,y,c)=>{if(x>=0&&x<W&&y>=0&&y<H)px[y*W+x]=c};
const tw=t=>{let w=0;for(const ch of t)w+=ch===' '?3:(G[ch]?G[ch][0]+1:4);return w-1};
function text(x,y,t,c,right,maxX=W){if(right)x-=tw(t);for(const ch of t){if(ch===' '){x+=3;continue}const g=G[ch];if(!g){x+=4;continue}
  const [gw,bits]=g;if(x+gw>maxX)break;for(let r=0;r<8;r++)for(let k=0;k<gw;k++)if(bits[r*gw+k]==='1')set(x+k,y+r,c);x+=gw+1}return x}
function circle(x,y,c){CIRCLE.forEach((row,r)=>[...row].forEach((ch,k)=>{if(ch==='X')set(x+k,y+r,c)}))}
function bullet(x,y,n){circle(x,y,n==='1'?C.g:C.b);[...SMALL[n]].forEach((b,i)=>{if(b==='1')set(x+3+i%3,y+2+(i/3|0),[255,255,255])})}
function nsb(x,y,l){circle(x,y,C.sound);[...NS[l]].forEach((b,i)=>{if(b==='1')set(x+2+i%5,y+2+(i/5|0),null)})}
function icon(x,y,k){ICON[k].forEach((row,r)=>[...row].forEach((ch,j)=>{if(ch==='X')set(x+j,y+r,C.ic)}))}
function hline(y,c){for(let x=0;x<W;x+=2)set(x,y,c)}
const dimc=(c,f)=>c.map(v=>Math.round(v*f));

function compose(s){
  px=new Array(W*H).fill(null);
  if(!s.on){text(64-(tw('OFF')>>1),60,'OFF',C.dim);return}
  const name=(SHORT[s.station]||s.station).toUpperCase();
  const now=new Date(),h=now.getHours()%12||12,mm=String(now.getMinutes()).padStart(2,'0'),clock=h+':'+mm;
  const cx=W-1-tw(clock); text(1,1,name,C.w,false,cx-3); text(W-1,1,clock,C.clock,true);
  // blink the colon by switching its LEDs off, so the hour never shifts
  if(now.getSeconds()%2===0){const x0=W-1-tw(':'+mm);for(let x=x0;x<x0+G[':'][0];x++)for(let yy=1;yy<9;yy++)set(x,yy,null)}
  hline(10,C.grey); let y=13;
  if(!s.rows.length){text(1,y,'No trains soon',C.dim);y+=10}
  for(const r of s.rows.slice(0,4)){
    const c=r.line==='1'?C.g:C.b, col=r.live?c:dimc(c,.55);
    const t=r.t.map(m=>m===0?'now':String(m)).join(', ');
    const tx=W-1-tw(t);
    bullet(0,y-1,r.line); text(11,y,SHORT[r.head]||r.head,col,false,tx-3); text(W-1,y,t,col,true); y+=10}
  // connections, like the web board: only where there's another Link line or something in XFER
  const links=BOTH.includes(s.station)?['1','2']:EAST.includes(s.station)?['2']:['1'], extra=XFER[s.station]||[];
  if(links.length>1||extra.length){let x=0;for(const it of [...links,...extra]){
      if(it==='1'||it==='2')bullet(x,y+1,it);else if(it==='N'||it==='S')nsb(x,y+1,it);else icon(x,y+1,it);x+=11}
    hline(y+12,C.grey);y+=15}
  else{hline(y+1,C.grey);y+=4}
  text(1,y,'LEAVE-BY TIME',dimc(C.a,.5)); text(1,y+9,'coming with home/work',dimc(C.a,.35));
  hline(118,C.grey); text(1,119,s.inHome?'In Apple Home':'Not in Apple Home yet',C.dim);
}
function draw(s){
  compose(s);
  const cv=document.getElementById('c'),g=cv.getContext('2d'),cell=cv.width/W,lv=s.on?.4+.6*Math.sqrt(s.level/255):1; /* eyes see LED dimming on a curve: 20% in Home still looks fairly bright */
  g.fillStyle='#07080b';g.fillRect(0,0,cv.width,cv.height);
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){const c=px[y*W+x];g.beginPath();g.arc(x*cell+cell/2,y*cell+cell/2,cell*.38,0,7);
    if(c){const [r,gg,b]=dimc(c,lv);g.fillStyle=`rgb(${r},${gg},${b})`;g.shadowColor=g.fillStyle;g.shadowBlur=cell*.9}else{g.fillStyle='#14161b';g.shadowBlur=0}
    g.fill()}
  g.shadowBlur=0;
}
let state=null;
async function poll(){try{const r=await fetch('state.json',{cache:'no-store'});state=await r.json();
    const p=document.getElementById('power');p.textContent=state.on?'On':'Off';p.setAttribute('aria-pressed',state.on);
    document.getElementById('status').textContent=`${state.station} · trains updated ${state.age}s ago`+(state.on?'':' · off (turn it on here, on the board or in Apple Home)');draw(state)}
  catch(e){document.getElementById('status').textContent="Can't reach the board. Is it on and on this Wi-Fi?"}}
async function act(path){try{await fetch(path,{method:'POST'})}catch(e){}poll()}
document.getElementById('prev').onclick=()=>act('station?d=-1');
document.getElementById('next').onclick=()=>act('station?d=1');
document.getElementById('power').onclick=()=>act('power');
poll();setInterval(poll,1500);setInterval(()=>{if(state)draw(state)},1000);
</script></body></html>
)HTML";
