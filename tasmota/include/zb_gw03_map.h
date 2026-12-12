// ZB-GW03 only. The ESP32 can serve this page directly from flash.
#pragma once

struct Gw03ZigbeeStrings {
  const char *operator[](uint16_t index) const {
    if (index >= ZB_WEB_VIS_JS_BEFORE) {
      if (index < ZB_WEB_AUTO_REFRESH) { return ""; }
      index -= ZB_WEB_AUTO_REFRESH - ZB_WEB_VIS_JS_BEFORE;
    }
    return ZB_WEB_U + index;
  }
};
static_assert(sizeof(ZB_WEB_U) == 926, "Check GW03 Zigbee WebUI string offsets");

// Names are emitted as escaped text by the mapper and read only as text.
// One fan per origin keeps every LQI readable, even on a narrow phone.
const char HTTP_GW03_MAP[] PROGMEM = R"GW03(<style>
#gm{font-size:.92rem;line-height:1.5;text-align:left}
#gm header,#gm nav{display:flex;align-items:center;gap:8px;flex-wrap:wrap}
#gm header{justify-content:space-between;margin:12px 0}
#gm header b{font-size:1.07rem}
#gm small,#gm header span,#gm nav,#gm p{font-size:.8rem;color:var(--gw-muted,var(--c_txt))}
#gm select{width:100%;color:var(--c_txt);background:var(--c_frm)}
#gm nav{margin:10px 0 6px;gap:6px 12px}
#gm .dot:before{content:'';display:inline-block;width:8px;height:8px;border-radius:50%;background:var(--c_btn);margin-right:5px}
#gm .r:before{background:#dc9333;border-radius:2px}
#gm .e:before{background:#688cd5}
#gm .u:before{background:#9198a4}
#gm article{display:grid;grid-template-columns:minmax(0,1fr) clamp(68px,21%,106px) minmax(0,1fr);align-items:center;border-top:1px solid var(--gw-line,#8885);padding:8px 0}
#gm button{width:100%;min-width:0;padding:7px 6px;background:var(--c_frm);color:var(--c_txt);border:1px solid var(--gw-line,#8885);border-radius:10px;text-align:left;font:600 .87rem/1.35 system-ui,sans-serif;box-shadow:none}
#gm button:hover,#gm button.o{border-color:var(--c_btn);background:var(--gw-tint,var(--c_frm))}
#gm button:after{display:none}
#gm button span{display:block;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
#gm small{display:block;font:400 .76rem/1.4 monospace;margin:2px 0 0 13px}
#gm aside,#gm section{display:grid;grid-auto-rows:66px;align-items:center;position:relative}
#gm svg{position:absolute;inset:0;width:100%;height:100%;stroke:var(--c_btn);stroke-opacity:.67;fill:none}
#gm em{position:relative;justify-self:center;background:var(--c_bg);border:1px solid var(--gw-line,#8885);border-radius:7px;font:600 .81rem/1.6 system-ui,sans-serif;padding:0 6px;font-variant-numeric:tabular-nums}
#gm .solo{grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}
#gm p{margin:6px 0}
</style>
<section id="gm">
<header><b>网络拓扑</b><span id="gm-count"></span></header>
<select id="gm-pick" aria-label="按节点查看相邻链路"><option value="">全部链路</option></select>
<nav aria-label="节点图例"><span class="dot o">协调器</span><span class="dot r">路由器</span><span class="dot e">终端</span></nav>
<p>点选节点查看相邻链路。连线上的数字为本次扫描的 LQI，横线表示暂无读数。</p>
<main id="gm-graph"></main>
<template id="gm-svg"><svg aria-hidden="true" preserveAspectRatio="none"><path/></svg></template>
</section>
<script>
(()=>{
const $=id=>document.getElementById('gm-'+id),pick=$('pick'),graph=$('graph');
const el=(p,t,s)=>{const x=document.createElement(t);if(s!=null)x.textContent=s;p.appendChild(x);return x};
const data=document.getElementById('gw-data'),nodes=new Map(),edges=[],linked=new Set();
nodes.set('0x0000',{name:'协调器',g:'o'});
for(const x of data.querySelectorAll('span'))nodes.set(x.dataset.n,{name:x.textContent,g:x.dataset.g});
for(const x of data.querySelectorAll('i')){
  const {a,b,q}=x.dataset;
  for(const id of [a,b]){
    if(!nodes.has(id))nodes.set(id,{name:'未知节点',g:'u'});
    linked.add(id);
  }
  edges.push([a,b,+q]);
}
data.remove();
$('count').textContent=nodes.size+' 个节点 · '+edges.length+' 条链路';
for(const [id,n] of nodes)el(pick,'option',(n.name?n.name+' · ':'')+id).value=id;
function node(p,id){
  const n=nodes.get(id),b=el(p,'button');
  b.type='button';b.className=n.g;
  b.title=(n.name?n.name+' · ':'')+id;
  el(b,'span',n.name||id).className='dot '+n.g;
  el(b,'small',n.name?id:({r:'路由器',e:'终端'}[n.g]||'未知节点'));
  b.onclick=()=>{pick.value=pick.value===id?'':id;draw();pick.focus();pick.scrollIntoView({block:'nearest'})};
}
function draw(){
  graph.textContent='';
  const chosen=pick.value,groups=new Map();
  for(let [a,b,q] of edges){
    if(chosen&&chosen!==a&&chosen!==b)continue;
    if(chosen===b||(!chosen&&nodes.get(a).g==='e'&&nodes.get(b).g==='r'))[a,b]=[b,a];
    if(!groups.has(a))groups.set(a,[]);
    groups.get(a).push([b,q]);
  }
  for(const [id,links] of groups){
    const row=el(graph,'article');node(row,id);
    const middle=el(row,'aside'),right=el(row,'section');
    const svg=$('svg').content.firstChild.cloneNode(true);
    const h=links.length*66;
    svg.setAttribute('viewBox','0 0 100 '+h);middle.appendChild(svg);
    let path='';
    links.forEach(([other,q],i)=>{
      const y=33+66*i;
      path+='M0 '+h/2+' C30 '+h/2+' 6 '+y+' 40 '+y+' H100 ';
      const label=el(middle,'em',q||'—');
      label.setAttribute('aria-label','LQI '+(q||'暂无读数'));
      node(right,other);
    });
    svg.firstChild.setAttribute('d',path);
    svg.firstChild.setAttribute('vector-effect','non-scaling-stroke');
  }
  const rest=[...nodes.keys()].filter(id=>!linked.has(id)&&(!chosen||id===chosen));
  if(rest.length){
    el(graph,'p','本次未发现相邻链路');
    const row=el(graph,'article');row.className='solo';
    for(const id of rest)node(row,id);
  }
}
pick.onchange=draw;draw();
})();
</script>)GW03";
