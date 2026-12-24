// pagina_web.h - Interfaccia web completa: HTML, CSS e JavaScript senza risorse esterne.
// I testi scritti dall'utente entrano nella pagina solo con textContent o value: niente HTML iniettato.
#pragma once
#include <Arduino.h>

static const char PAGINA_WEB[] PROGMEM = R"PAGINA(<!DOCTYPE html>
<html lang="it"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="color-scheme" content="light dark"><title>Centralina</title>
<style>
:root{--sf:#e9edec;--carta:#fff;--ink:#14201d;--sec:#56645f;--riga:#d3dbd8;--acc:#0f5f57;--accink:#fff;--ok:#1c8f4d;--ko:#d22b2b;--avv:#b86a00;--carr:#c3cdca;--vetro:#5d6f6b;--vano:#2c3835;--spento:#8e9a96}
@media(prefers-color-scheme:dark){:root{--sf:#0f1514;--carta:#1a2321;--ink:#e8efed;--sec:#9dada8;--riga:#2d3a37;--acc:#5cc4b6;--accink:#06201c;--ok:#3fc67a;--ko:#ff5a54;--avv:#f0a63a;--carr:#3b4946;--vetro:#1d2826;--vano:#050807;--spento:#6d7a76}}
*{box-sizing:border-box}
html{-webkit-text-size-adjust:100%}
body{margin:0;background:var(--sf);color:var(--ink);font:16px/1.4 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;padding-bottom:calc(66px + env(safe-area-inset-bottom))}
main{max-width:520px;margin:0 auto;padding:10px 14px}
h1{font-size:1.25rem;margin:8px 0 12px}
h2{font-size:1rem;margin:0 0 8px}
p{margin:0 0 10px}
button,input,select{font:inherit;color:inherit}
button{cursor:pointer;border:1px solid var(--riga);background:var(--carta);border-radius:10px;padding:10px 12px;min-height:44px}
button:disabled{opacity:.45;cursor:default}
:focus-visible{outline:3px solid var(--acc);outline-offset:2px}
.carta{background:var(--carta);border-radius:14px;padding:12px 14px;margin-bottom:10px}
.nota{color:var(--sec);font-size:.875rem}
.num{font-variant-numeric:tabular-nums}
[hidden]{display:none!important}
/* avvisi in alto */
.striscia{border-radius:12px;padding:10px 12px;margin-bottom:8px;display:flex;gap:10px;align-items:center;justify-content:space-between;font-weight:600}
.striscia button{min-height:38px;padding:6px 12px;background:transparent;border-color:currentColor;flex:none}
#persa{background:var(--ink);color:var(--sf)}
#officina{background:#f2b632;color:#1d1500}
#pindef{background:var(--carta);border:1px solid var(--avv);font-weight:500;font-size:.9rem}
/* testata di stato */
.testa{display:flex;align-items:baseline;justify-content:space-between;gap:8px}
#stato{font-size:1.65rem;font-weight:750;letter-spacing:-.01em;line-height:1.15}
#stato.arm{color:var(--ok)}#stato.all{color:var(--ko)}#stato.tmp{color:var(--avv)}
#dett{color:var(--sec);min-height:1.4em;font-size:.95rem}
/* auto */
#auto{display:block;width:100%;height:auto;max-height:352px;margin:2px auto 4px}
#auto .carr{fill:var(--carr)}#auto .vetro{fill:var(--vetro)}#auto .vano{fill:var(--vano)}#auto .tetto{fill:var(--carr);stroke:var(--vetro);stroke-width:1.5}
.zona{stroke-width:2.5;stroke-linejoin:round;transition:transform .45s ease}
.zona .pan{fill:var(--spento);stroke:var(--spento);transition:fill .2s}
.zona.ch .pan{fill:var(--ok);stroke:var(--ok)}
.zona.ap .pan{fill:var(--ko);stroke:var(--ko)}
.zona.es .pan{fill:transparent;stroke:var(--spento);stroke-dasharray:5 4}
.zona.al .pan{fill:var(--ko);stroke:var(--ko);animation:lampo .6s steps(2,jump-none) infinite}
#z0{transform-origin:96px 158px}#z1{transform-origin:204px 158px}#z2{transform-origin:96px 236px}#z3{transform-origin:204px 236px}
#z0.apre,#z2.apre{transform:rotate(58deg)}#z1.apre,#z3.apre{transform:rotate(-58deg)}
#z5{transform-origin:150px 124px}#z5.apre{transform:scaleY(.34)}
#z4{transform-origin:150px 340px}#z4.apre{transform:scaleY(.34)}
.tre #z0 .pan,.tre #z1 .pan{transform:scaleY(1.28);transform-box:fill-box;transform-origin:50% 0}
.fr{fill:#7d6a45}.lampeggia .fr{fill:#ffae1a;animation:lampo .75s steps(2,jump-none) infinite}
@keyframes lampo{0%{opacity:1}100%{opacity:.22}}
.persa #auto{filter:grayscale(1);opacity:.4}.persa #auto *{animation:none!important}
#lucc{fill:none;stroke:var(--ink);stroke-width:5;stroke-linecap:round}#lucc rect{fill:var(--ink)}
.arm #lucc{stroke:var(--ok)}.arm #lucc rect{fill:var(--ok)}
.simb{font:700 13px system-ui,sans-serif;text-anchor:middle}
#zone{display:grid;grid-template-columns:1fr 1fr;gap:5px 12px;list-style:none;margin:0 0 10px;padding:0;font-size:.9rem}
#zone li{display:flex;justify-content:space-between;gap:6px;border-bottom:1px solid var(--riga);padding:3px 0;min-width:0}
#zone .n{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
#zone .s{font-weight:650;flex:none}.s.ch{color:var(--ok)}.s.ap,.s.al{color:var(--ko)}.s.es{color:var(--sec);font-weight:500}
#grande{width:100%;min-height:58px;font-size:1.2rem;font-weight:750;letter-spacing:.03em;border:0;border-radius:14px;background:var(--acc);color:var(--accink);margin-bottom:10px}
#grande.dis{background:var(--ink);color:var(--sf)}
.rapide{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-bottom:10px}
.rapide>*{font-size:.88rem;padding:8px 4px;text-align:center}
a.bot{display:flex;align-items:center;justify-content:center;border:1px solid var(--riga);background:var(--carta);border-radius:10px;min-height:44px;color:inherit;text-decoration:none}
a.bot:not([href]){opacity:.45}
.righe{display:grid;grid-template-columns:auto 1fr;gap:4px 14px;margin:0}.righe dt{color:var(--sec)}.righe dd{margin:0;text-align:right;font-weight:600}
.bassa{color:var(--ko)}
/* impostazioni */
details{background:var(--carta);border-radius:12px;margin-bottom:8px}
summary{padding:13px 14px;font-weight:650;cursor:pointer}
details>div{padding:0 14px 12px}
.campo{display:grid;grid-template-columns:1fr minmax(96px,46%);gap:10px;align-items:center;padding:7px 0;border-top:1px solid var(--riga)}
.campo small{display:block;color:var(--sec)}
.campo input:not([type=checkbox]),.campo select,dialog input{width:100%;min-height:42px;border:1px solid var(--spento);border-radius:8px;background:var(--sf);padding:6px 9px}
.campo input[type=checkbox]{width:26px;height:26px;justify-self:end;accent-color:var(--acc)}
.campo .errato{border:2px solid var(--ko)}
.gruppo{border-top:1px solid var(--riga);padding:9px 0 4px}.gruppo b{display:block;margin-bottom:4px}.gruppo .campo{border:0;padding:3px 0}
.spunte{display:grid;grid-template-columns:1fr 1fr;gap:4px}.spunte label{display:flex;align-items:center;gap:8px;min-height:36px;font-size:.92rem}.spunte input{width:22px;height:22px;accent-color:var(--acc)}
.salva{position:sticky;bottom:calc(66px + env(safe-area-inset-bottom));display:flex;gap:8px;padding:8px 0;background:var(--sf)}
.salva button{flex:1}.primo{background:var(--acc);color:var(--accink);border-color:var(--acc);font-weight:650}
.pericolo{color:var(--ko);border-color:var(--ko)}
/* prove, registro */
.prova{display:grid;grid-template-columns:1fr auto;gap:2px 10px;align-items:center;padding:9px 0;border-top:1px solid var(--riga)}.prova:first-of-type{border-top:0}
.prova button{grid-row:span 2;min-width:84px}.prova small{color:var(--sec)}
#lista{list-style:none;margin:0;padding:0}#lista li{display:grid;grid-template-columns:88px 1fr;gap:8px;padding:8px 0;border-top:1px solid var(--riga);font-size:.92rem}#lista li.al{color:var(--ko);font-weight:650}#lista time{color:var(--sec);font-weight:400}
nav{position:fixed;inset:auto 0 0 0;background:var(--carta);border-top:1px solid var(--riga);padding-bottom:env(safe-area-inset-bottom);z-index:2}
nav div{max-width:520px;margin:0 auto;display:grid;grid-template-columns:repeat(4,1fr)}
nav button{border:0;border-radius:0;background:none;min-height:62px;font-size:.78rem;padding:6px 2px;color:var(--sec)}
nav svg{display:block;margin:0 auto 3px;width:24px;height:24px;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}
nav button[aria-current=page]{color:var(--acc);font-weight:700;box-shadow:inset 0 3px var(--acc)}
dialog{border:0;border-radius:16px;padding:18px;width:min(92vw,360px);background:var(--carta);color:var(--ink)}dialog::backdrop{background:#0009}
dialog input{font-size:1.4rem;margin:6px 0 4px}dialog .due{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:12px}
#avviso{position:fixed;left:50%;transform:translateX(-50%);bottom:calc(80px + env(safe-area-inset-bottom));background:var(--ink);color:var(--sf);padding:11px 16px;border-radius:12px;width:max-content;max-width:92vw;z-index:5}
@media(prefers-reduced-motion:reduce){.zona,.zona .pan{transition:none}.zona.al .pan,.lampeggia .fr{animation-duration:2s}}
</style></head><body>
<main>
<div id="persa" class="striscia" role="alert" hidden><span id="persat">Collegamento perso</span></div>
<div id="officina" class="striscia" role="status" hidden><span>OFFICINA: antifurto disattivato, blocco motore rilasciato</span><button id="riattiva">Riattiva</button></div>

<section id="p-auto">
 <div class="testa"><div id="stato" role="status">In attesa dei dati</div><div id="ora" class="nota num"></div></div>
 <div id="dett"></div>
 <svg id="auto" viewBox="-40 8 380 392" role="img" aria-label="Auto vista dall'alto">
  <g transform="translate(150 0) scale(1.36 1) translate(-150 0)">
  <g class="vano"><rect x="84" y="86" width="16" height="30" rx="5"/><rect x="200" y="86" width="16" height="30" rx="5"/><rect x="84" y="318" width="16" height="30" rx="5"/><rect x="200" y="318" width="16" height="30" rx="5"/></g>
  <path class="carr" d="M108 34Q150 12 192 34Q206 44 206 74V346Q206 378 194 386Q150 398 106 386Q94 378 94 346V74Q94 44 108 34Z"/>
  <path class="vano" d="M106 122Q104 70 114 46Q150 32 186 46Q196 70 194 122Q150 110 106 122Z"/>
  <path class="vano" d="M108 340Q150 350 192 340L190 374Q150 385 110 374Z"/>
  <path class="vetro" d="M107 128Q150 114 193 128L183 166Q150 156 117 166Z"/><path class="vetro" d="M116 304Q150 313 184 304L191 334Q150 344 109 334Z"/>
  <path class="vetro" d="M105 142L114 172V298L105 322ZM195 142L186 172V298L195 322Z"/>
  <path class="tetto" d="M118 168Q150 158 182 168V302Q150 311 118 302Z"/>
  <g id="fari"><path class="fr" d="M99 58L111 40L116 47L106 66Z"/><path class="fr" d="M201 58L189 40L184 47L194 66Z"/><path class="fr" d="M97 358L108 362L110 384L101 377Z"/><path class="fr" d="M203 358L192 362L190 384L199 377Z"/></g>
  <g class="zona" id="z5"><path class="pan" d="M110 121Q108 74 117 50Q150 37 183 50Q192 74 190 121Q150 109 110 121Z"/></g>
  <g class="zona" id="z4"><path class="pan" d="M112 343Q150 352 188 343L186 371Q150 381 114 371Z"/></g>
  <g class="zona" id="z0"><path class="pan" d="M92 158H100V230H92Z"/></g><g class="zona" id="z1"><path class="pan" d="M200 158H208V230H200Z"/></g>
  <g class="zona" id="z2"><path class="pan" d="M92 236H100V300H92Z"/></g><g class="zona" id="z3"><path class="pan" d="M200 236H208V300H200Z"/></g>
  </g>
  <g id="lucc"><path id="arco" d="M139 211V201A11 11 0 0 1 161 201V211"/><rect x="133" y="211" width="34" height="26" rx="4" stroke="none"/></g>
  <g id="sq" hidden><circle cx="136" cy="265" r="13" fill="none" stroke="var(--avv)" stroke-width="3"/><path d="M136 257V265" stroke="var(--avv)" stroke-width="4" stroke-linecap="round"/><title>Quadro acceso</title></g>
  <g id="sb" hidden><circle cx="165" cy="265" r="13" fill="var(--ko)"/><path d="M157 265H173" stroke="#fff" stroke-width="4.5" stroke-linecap="round"/><title>Blocco motore attivo</title></g>
 </svg>
 <ul id="zone"></ul>
 <button id="grande" disabled>INSERISCI</button>
 <div class="rapide"><button id="b-sirena">Ferma sirena</button><button id="b-trova">Trovami</button><a class="bot" id="b-mappa" target="_blank" rel="noopener noreferrer">Mappa</a></div>
 <div id="pindef" class="striscia" hidden><span>Il PIN è ancora quello di serie: cambialo in Impostazioni, Rete e accesso.</span></div>
 <div class="carta"><dl class="righe num"><dt>Batteria auto</dt><dd id="r-va">–</dd><dt>Tampone</dt><dd id="r-vt">–</dd><dt>Modem</dt><dd id="r-mo">–</dd><dt>GPS</dt><dd id="r-gps">–</dd><dt>Ultimo evento</dt><dd id="r-ult">–</dd></dl></div>
 <div class="carta"><h2>Modi speciali</h2>
  <div class="prova"><span>Traghetto o carro attrezzi</span><button id="b-tragh">Inserisci</button><small>Inserisce senza sensore di movimento e GPS, solo per questa volta</small></div>
  <div class="prova"><span>Officina</span><button id="b-off">Attiva</button><small>Antifurto disattivato e motore libero finché non lo riattivi con il PIN</small></div></div>
</section>

<section id="p-imp" hidden><h1>Impostazioni</h1><p id="imp-no" class="nota"></p><form id="form" autocomplete="off"></form></section>

<section id="p-prove" hidden><h1>Prove</h1><p id="prove-no" class="nota"></p>
 <div class="carta"><h2>Zone in diretta</h2><ul id="zone2" style="list-style:none;margin:0;padding:0"></ul></div>
 <div class="carta" id="prove"></div></section>

<section id="p-reg" hidden><h1>Registro</h1><div class="carta"><label style="display:flex;gap:10px;align-items:center;min-height:44px"><input type="checkbox" id="solo" style="width:22px;height:22px;accent-color:var(--acc)">Solo allarmi</label><ul id="lista" class="num"></ul></div></section>
</main>
<nav><div>
 <button data-p="auto" aria-current="page"><svg viewBox="0 0 24 24"><path d="M4 16V12L6.5 6.5H17.5L20 12V16ZM4 12H20M7 16V18.5M17 16V18.5"/></svg>Auto</button>
 <button data-p="imp"><svg viewBox="0 0 24 24"><path d="M4 7H20M4 12H20M4 17H20"/><path fill="currentColor" d="M8 5V9M16 10V14M10 15V19"/></svg>Impostazioni</button>
 <button data-p="prove"><svg viewBox="0 0 24 24"><path d="M9 4H15M10 4V10L5 19H19L14 10V4M7.5 15H16.5"/></svg>Prove</button>
 <button data-p="reg"><svg viewBox="0 0 24 24"><path d="M6 4H18V20H6ZM9 9H15M9 13H15"/></svg>Registro</button>
</div></nav>
<dialog id="dlg"><form method="dialog" id="dform"><h2 id="dtit"></h2><p id="dtxt" class="nota"></p><input id="dpin" type="password" inputmode="numeric" maxlength="8" autocomplete="off" aria-label="PIN"><p id="derr" class="bassa" role="alert"></p><div class="due"><button type="button" id="dno">Annulla</button><button class="primo" id="dsi">Conferma</button></div></form></dialog>
<div id="avviso" role="status" hidden></div>
)PAGINA"
R"PAGINA(<script>
'use strict';
const $=i=>document.getElementById(i);
function el(t,a,...f){const e=document.createElement(t);for(const k in a||{}){if(k in e&&k!=='list')e[k]=a[k];else e.setAttribute(k,a[k]);}for(const x of f)e.append(x);return e;}
let S=null,pag='auto',ultimoOk=0,cfg=null,tAvv;
const mostra=(i,v)=>{const e=$(i);if(v)e.removeAttribute('hidden');else e.setAttribute('hidden','');};
function avviso(t){const a=$('avviso');a.textContent=t;a.hidden=false;clearTimeout(tAvv);tAvv=setTimeout(()=>a.hidden=true,3800);}

// ---- rete: comandi solo in POST, il PIN viaggia nel corpo e non resta salvato nella pagina
async function chiama(u,dati){
 const c=new AbortController(),t=setTimeout(()=>c.abort(),dati?6000:2500);
 try{const r=await fetch(u,dati?{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded','X-Centralina':'1'},body:new URLSearchParams(dati),signal:c.signal,cache:'no-store'}:{signal:c.signal,cache:'no-store'});
  let j={};try{j=await r.json();}catch(e){}return{s:r.status,j};}
 catch(e){return{s:0,j:{errore:'Nessuna risposta dalla centralina'}};}finally{clearTimeout(t);}
}
async function api(u,dati,titolo){
 let r=await chiama(u,dati);
 while(r.s===401){if(!await chiediPin(titolo||'Serve il PIN'))return null;r=await chiama(u,dati);}
 if(r.s!==200){avviso(r.j.errore||'Errore '+r.s);return null;}
 return r.j;
}
function finestra(tit,txt,pin,si){return new Promise(ris=>{const d=$('dlg');$('dtit').textContent=tit;$('dtxt').textContent=txt;$('dpin').value='';$('dpin').hidden=!pin;$('derr').textContent='';$('dsi').textContent=si||'Conferma';$('dsi').className=pin?'primo':'pericolo';
 const chiudi=v=>{$('dform').onsubmit=$('dno').onclick=d.oncancel=null;$('dpin').value='';d.close();ris(v);};
 $('dno').onclick=()=>chiudi(false);d.oncancel=e=>{e.preventDefault();chiudi(false);};
 $('dform').onsubmit=async e=>{e.preventDefault();if(!pin)return chiudi(true);const r=await chiama('/api/accedi',{pin:$('dpin').value});if(r.s===200)chiudi(true);else{$('derr').textContent=r.j.errore||'PIN non accettato';$('dpin').value='';$('dpin').focus();}};
 d.showModal();(pin?$('dpin'):$('dno')).focus();});}
const chiediPin=t=>finestra(t,'La sessione resta aperta per 5 minuti.',true);
async function comando(c,v,tit){const r=await api('/api/comando',v===undefined?{c}:{c,v},tit);if(r&&r.msg)avviso(r.msg);aggiorna();return r;}

// ---- pagina Auto
const STATI=['Disinserito','Uscita','Inserito','Ingresso','ALLARME'];
const volt=m=>(m/1000).toFixed(2).replace('.',',')+' V';
function zonaTesto(z){if(z.al)return['al','allarme'];if(!z.u)return['es',z.a?'esclusa, aperta':'esclusa'];if(z.a)return['ap','aperta'];return['ch','chiusa'];}
function eta(s){return s<90?s+' s fa':s<5400?Math.round(s/60)+' min fa':Math.round(s/3600)+' h fa';}
function disegna(){
 const s=S,arm=s.stato>=1;
 const t=$('stato');t.textContent=s.officina?'Officina':STATI[s.stato];t.className=s.stato===4?'all':s.stato===2?'arm':s.stato===1||s.stato===3?'tmp':'';
 $('ora').textContent=s.ora||'ora non disponibile';
 const aperte=s.z.filter(z=>z.p&&z.u&&z.a).map(z=>z.n),d=[];
 if(s.stato===1)d.push('Sorveglia tra '+s.resta+' s');if(s.stato===3)d.push('Disinserisci entro '+s.resta+' s');
 if(s.stato===4)d.push('Causa: '+s.causa+(s.sirena?'':' (sirena ferma)'));
 if(s.quadro&&s.causa!=='quadro acceso')d.push('Quadro acceso');if(s.blocco)d.push('Blocco motore attivo');if(s.attesa)d.push('Blocco in attesa del quadro spento');if(s.sospeso)d.push('Blocco motore sospeso');
 if(s.traghetto)d.push('Modo traghetto');if(!s.v12)d.push('12 V auto assente');if(s.stato!==4&&aperte.length)d.push((s.stato>=2?'Aperto e non sorvegliato: ':'Aperto: ')+aperte.join(', '));if(s.stato!==4&&s.memoria)d.push('C\'è stato un allarme');
 $('dett').textContent=d.join(' · ')||(arm?'Tutto chiuso, zone sorvegliate':'Tutto chiuso');
 const a=$('auto');a.setAttribute('class',(s.porte===3?'tre ':'')+(s.stato>=2?'arm ':'')+(s.frecce?'lampeggia':''));
 a.setAttribute('aria-label','Auto vista dall\'alto. '+$('stato').textContent+'. '+$('dett').textContent);
 $('arco').setAttribute('d',arm?'M139 211V201A11 11 0 0 1 161 201V211':'M139 211V195A11 11 0 0 1 161 195V199');
 mostra('sq',s.quadro);mostra('sb',s.blocco);
 const ul=$('zone'),u2=$('zone2');ul.textContent='';u2.textContent='';
 s.z.forEach((z,i)=>{mostra('z'+i,z.p);if(!z.p)return;let[c,x]=zonaTesto(z);if(i>3)x=x.replace(/a(?=,|$)/g,'o');$('z'+i).setAttribute('class','zona '+c+(z.a?' apre':''));
  const li=()=>el('li',{},el('span',{className:'n',textContent:z.n}),el('span',{className:'s '+c,textContent:x}));ul.append(li());const q=li();q.className='campo';q.lastChild.style.textAlign='right';u2.append(q);});
 const g=$('grande');g.textContent=arm?'DISINSERISCI':s.attesa?'ANNULLA IL BLOCCO IN ATTESA':'INSERISCI';g.className=arm||s.attesa?'dis':'';g.disabled=s.officina;
 $('b-sirena').disabled=!s.sirena;$('b-trova').disabled=s.stato>=3;$('b-tragh').disabled=arm||s.officina;$('b-off').disabled=s.officina;mostra('officina',s.officina);mostra('pindef',s.pindef);
 const m=$('b-mappa');if(s.gps.ok)m.href='https://maps.google.com/?q='+s.gps.lat.toFixed(6)+','+s.gps.lon.toFixed(6);else m.removeAttribute('href');
 const va=$('r-va');va.textContent=s.v12?volt(s.va):'assente';va.className=!s.v12||s.bassa?'bassa':'';$('r-vt').textContent=volt(s.vt);
 const mo=s.modem;$('r-mo').textContent=!mo.p?'in avvio':!mo.sim?'SIM non pronta':!mo.reg?'senza rete':mo.csq>31?'in rete':'segnale '+Math.round(mo.csq/31*100)+' %';
 $('r-gps').textContent=s.gps.ok?(s.gps.quando||'posizione nota')+(s.gps.on?', acceso':''):s.gps.on?'in ricerca':'nessuna posizione';$('r-ult').textContent=s.ult?frase(s.ult)+(s.ult[0]?', '+s.ult[0]:''):'nessuno';
 const no=s.stato!==0;$('imp-no').textContent=no?'Si può salvare solo ad antifurto disinserito.':'';$('prove-no').textContent=no?'Le prove funzionano solo ad antifurto disinserito.':'Le prove chiedono il PIN.';
 for(const b of document.querySelectorAll('[data-prova],[data-salva]'))b.disabled=no;
 if($('v-tele'))aggiornaProve();
}
function persa(){const f=Math.round((Date.now()-ultimoOk)/1000),k=ultimoOk&&f>=4;document.body.classList.toggle('persa',!!k);mostra('persa',k||!ultimoOk&&S===null&&performance.now()>5000);
 $('persat').textContent=ultimoOk?'Collegamento perso: dati fermi da '+f+' s':'Collegamento perso: la centralina non risponde';if(k){$('grande').disabled=true;$('b-sirena').disabled=true;}}
let inCorso=false;
async function aggiorna(){if(inCorso)return;inCorso=true;const r=await chiama('/api/stato');inCorso=false;if(r.s===200){S=r.j;ultimoOk=Date.now();disegna();}persa();}

// ---- registro
const EVENTI=['Avvio della centralina','Inserito','Sorveglianza attiva','Disinserito','Allarme','Fine allarme','Inserimento annullato','Inserimento rifiutato','Zona aperta, non sorvegliata','Zona di nuovo sorvegliata','Blocco motore in attesa del quadro spento','Blocco motore attivo','Blocco motore rilasciato','Blocco motore sospeso','Sirena fermata','Officina attivata','Officina disattivata','12 V auto assente','Batteria auto bassa','Tampone bassa','Batteria ripristinata','PIN errato','PIN bloccato per 15 minuti','Impostazioni cambiate','Modem riavviato','SMS non inviato','SMS da numero non autorizzato','Wi-Fi spento per batteria bassa','Wi-Fi riacceso','Prova eseguita'];
const CAUSE={6:'quadro acceso',7:'auto inclinata',8:'vibrazione prolungata',9:'auto spostata (GPS)',10:'12 V auto staccata',11:'12 V auto tornata'};
const FONTI=['','telecomando','web','SMS','pulsante nascosto','automatico'];
function frase(v){const[,t,c,f]=v;let x=EVENTI[t]||'Evento '+t;const k=c<6?(S?S.z[c].n:'zona '+(c+1)):CAUSE[c];if(k&&t!==11&&t!==12)x+=': '+k;if(FONTI[f])x+=' ('+FONTI[f]+')';return x;}
async function registro(){const j=await api('/api/registro');if(!j)return;const l=$('lista');l.textContent='';const solo=$('solo').checked;let n=0;
 for(const v of j.r){const al=v[1]===4;if(solo&&!al)continue;n++;l.append(el('li',{className:al?'al':''},el('time',{textContent:v[0]}),el('span',{textContent:frase(v)})));}
 if(!n)l.append(el('li',{},'',el('span',{textContent:solo?'Nessun allarme registrato.':'Nessun evento registrato.'})));}
$('solo').onchange=registro;

// ---- impostazioni. tipo: n numero, v volt, d decimi, b sì/no, o ora, s scelta, t taratura
const SEZ=[
['Auto','',[['variante','Avviamento','s',['A chiave','Pulsante start']],['porte','Porte','s',{3:'3 porte',5:'5 porte'}]],'La scelta dell\'avviamento precompila frecce e blocco motore: puoi cambiarli sotto.'],
['Zone','zone'],
['Tempi','',[['uscita','Tempo di uscita','n','s'],['ingresso','Tempo di ingresso (zone ritardate)','n','s'],['sirena','Durata allarme','n','s, sempre sotto i 3 minuti'],['maxall','Allarmi massimi per zona','n','']]],
['Sirena e squilli','',[['squilli','Squilli di conferma','b'],['notte','Squilli silenziosi di notte','b'],['notteda','Dalle','o'],['nottea','Alle','o']],'Il silenzioso vale solo per gli squilli, mai per l\'allarme, e solo con l\'ora valida.'],
['Frecce','',[['frmodo','Pulsante delle quattro frecce','s',['A ritorno (impulso)','A scatto (mantenuto)']],['frimp','Durata impulso','n','ms'],['frper','Tempo di un lampeggio','n','ms'],['frins','Lampeggi all\'inserimento','n',''],['frdis','Lampeggi al disinserimento','n',''],['frall','Lampeggiano in allarme','b']]],
['Blocco motore','',[['blocco','Usa il blocco motore','b'],['blporta','Quando si eccita','s',['Quadro acceso','Anche portiera']]],'Agisce solo sull\'avviamento e solo ad antifurto inserito: a quadro acceso, oppure anche durante l\'allarme di una portiera.'],
['Movimento','',[['sensore','Sensore di inclinazione e vibrazione','b'],['gradi','Inclinazione','d','gradi'],['vibra','Vibrazione','n','millesimi di g'],['gps','Controllo della posizione GPS','b'],['raggio','Raggio GPS','n','m']]],
['SMS','sms',[['intpos','Nuova posizione ogni','n','min'],['maxsms','SMS di posizione per evento, massimo','n','']]],
['Batterie','',[['vass','12 V assente sotto','v'],['vbassa','Batteria auto bassa sotto','v'],['vtamp','Tampone bassa sotto','v'],['vrip','Ripristino sopra','v'],['apoff','Spegni il Wi-Fi a batteria bassa','b'],['vap','Wi-Fi spento sotto','v'],['taraa','Taratura auto: volt letti col tester','t','va'],['tarat','Taratura tampone: volt letti col tester','t','vt']],'Lascia vuota la taratura per non cambiarla.'],
['Comodità','',[['autoins','Inserimento automatico dopo','n','min, 0 = spento'],['reins','Reinserimento se non apri dopo','n','min, 0 = spento']],'Mai con quadro acceso o porte aperte.'],
['Rete e accesso','rete'],['Copia e ripristino','copia']];
const F=$('form');F.noValidate=true;let campi={};
function campo(nome,tit,ctrl,nota){ctrl.id='c-'+nome;campi[nome]=ctrl;return el('div',{className:'campo'},el('label',{htmlFor:ctrl.id},tit,...(nota?[el('small',{textContent:nota})]:[])),ctrl);}
const lim=k=>cfg.lim[k]||[0,0];
function crea(c){const[k,tit,tipo,x]=c,v=cfg.v[k],[a,b]=lim(k);let e;
 if(tipo==='b'){e=el('input',{type:'checkbox',checked:!!v});return campo(k,tit,e);}
 if(tipo==='s'){e=el('select');for(const i in x)e.append(el('option',{value:i,textContent:x[i]}));e.value=v;return campo(k,tit,e);}
 if(tipo==='o'){e=el('input',{type:'time',value:String(v/60|0).padStart(2,'0')+':'+String(v%60).padStart(2,'0')});return campo(k,tit,e);}
 if(tipo==='t'){e=el('input',{type:'number',step:'0.01',inputMode:'decimal',placeholder:S?volt(S[x]):''});return campo(k,tit,e,'Ora coefficiente '+(v/10000).toFixed(4).replace('.',','));}
 const q=tipo==='v'?1000:tipo==='d'?10:1;e=el('input',{type:'number',value:v/q,min:a/q,max:b/q,step:q===1?1:q===10?.1:.05,inputMode:'decimal'});
 return campo(k,tit,e,(tipo==='v'?'V':x||'')+(a/q!==undefined?' ('+String(a/q).replace('.',',')+'–'+String(b/q).replace('.',',')+')':''));}
function leggi(c){const[k,,tipo,x]=c,e=campi[k];if(tipo==='b')return e.checked?1:0;if(tipo==='s')return+e.value;if(tipo==='o'){const[h,m]=e.value.split(':');return h*60+ +m;}
 if(tipo==='t')return e.value===''?cfg.v[k]:Math.round(cfg.v[k]*e.value*1000/Math.max(1,S[x]));if(e.value==='')return NaN;return Math.round(e.value*(tipo==='v'?1000:tipo==='d'?10:1));}
async function impostazioni(){const j=await api('/api/config');if(!j){F.textContent='';F.append(el('p',{textContent:'Per vedere le impostazioni serve il PIN.'}),el('button',{type:'button',textContent:'Inserisci il PIN',onclick:impostazioni}));return;}cfg=j;campi={};F.textContent='';
 for(const[t,sp,cc,nota]of SEZ){const d=el('div');if(nota)d.append(el('p',{className:'nota',textContent:nota}));
  if(sp==='zone')cfg.nomi.forEach((n,i)=>{const g=el('div',{className:'gruppo'},campo('zn'+i,'Nome',el('input',{value:n,maxLength:16}))),r=(k,ti,o)=>{const e=el('select');o.forEach((y,q)=>e.append(el('option',{value:q,textContent:y})));e.value=cfg.v[k+i];g.append(campo(k+i,ti,e));};
   r('zatt','Uso',['Esclusa','Attiva']);r('zrit','Allarme',['Immediato','Ritardato']);r('znc','Contatto a porta chiusa',['Aperto (NA)','Chiuso (NC)']);d.append(g);});
  if(sp==='sms')for(let i=0;i<3;i++){const g=el('div',{className:'gruppo'},campo('num'+i,'Numero '+(i+1),el('input',{type:'tel',placeholder:cfg.num[i]||'+39…'}),cfg.num[i]?'Salvato. Scrivi 0 per toglierlo':'Con prefisso internazionale'));
   const s=el('div',{className:'spunte'});['Allarmi','Auto spostata','Batterie','Inserimenti'].forEach((y,b)=>{const c=el('input',{type:'checkbox',checked:!!(cfg.v['avv'+i]&1<<b)});campi['avv'+i+'_'+b]=c;s.append(el('label',{},c,y));});g.append(s);d.append(g);}
  for(const c of cc||[])d.append(crea(c));
  if(sp==='rete')d.append(campo('rete','Nome della rete',el('input',{value:cfg.rete,maxLength:31}),'Meglio neutro, senza la parola antifurto'),campo('apw','Nuova password Wi-Fi',el('input',{type:'password',maxLength:63,autocomplete:'new-password'}),'Da 8 a 63 caratteri. Vuoto = non cambia'),campo('pin1','Nuovo PIN',el('input',{type:'password',inputMode:'numeric',maxLength:8,autocomplete:'new-password'}),'Da 4 a 8 cifre. Vuoto = non cambia'),campo('pin2','Ripeti il PIN',el('input',{type:'password',inputMode:'numeric',maxLength:8,autocomplete:'new-password'})));
  if(sp==='copia'){const f=el('input',{type:'file',accept:'.json,application/json',hidden:true});f.onchange=()=>importa(f);
   d.append(el('p',{className:'nota',textContent:'La copia non contiene password, PIN e numeri di telefono.'}),el('div',{className:'due',style:'display:grid;gap:8px'},el('button',{type:'button',textContent:'Esporta',onclick:esporta}),el('button',{type:'button',textContent:'Importa',onclick:()=>f.click()}),el('button',{type:'button',className:'pericolo',textContent:'Ripristino di fabbrica',onclick:fabbrica})),f);}
  F.append(el('details',{open:t==='Auto'},el('summary',{textContent:t}),d));}
 campi.variante.onchange=()=>{const st=campi.variante.value==='1';campi.frmodo.value=st?0:1;campi.blporta.value=st?1:0;avviso('Frecce e blocco motore precompilati per '+(st?'il pulsante start':'la chiave'));};
 const b=el('button',{className:'primo',textContent:'Salva',disabled:!!S&&S.stato!==0});b.dataset.salva=1;F.append(el('div',{className:'salva'},b));}
function errato(k){const e=campi[k];if(!e)return;const d=e.closest('details');if(d)d.open=true;e.classList.add('errato');e.scrollIntoView({block:'center'});e.focus();}
async function invia(o,msg){const r=await chiama('/api/config',o);if(r.s===401){if(!await chiediPin('PIN per salvare'))return;return invia(o,msg);}
 if(r.s!==200){avviso(r.j.errore||'Non salvato');if(r.j.campo)errato(r.j.campo);return;}avviso(r.j.rete?'Salvato. La rete Wi-Fi riparte: ricollegati':msg);cfg=null;if(!r.j.rete)impostazioni();aggiorna();}
F.onsubmit=e=>{e.preventDefault();for(const k in campi)campi[k].classList.remove('errato');const o={};
 for(const[,,cc]of SEZ)for(const c of cc||[]){const n=leggi(c);if(!Number.isFinite(n)){errato(c[0]);avviso('Manca un valore');return;}const[a,b]=lim(c[0]);if(n<a||n>b){errato(c[0]);avviso(c[1]+': valore fuori dai limiti');return;}o[c[0]]=n;}
 for(let i=0;i<6;i++){o['zn'+i]=campi['zn'+i].value;for(const k of['zatt','zrit','znc'])o[k+i]=campi[k+i].value;}
 for(let i=0;i<3;i++){let m=0;for(let b=0;b<4;b++)if(campi['avv'+i+'_'+b].checked)m|=1<<b;o['avv'+i]=m;if(campi['num'+i].value.trim())o['num'+i]=campi['num'+i].value.trim();}
 o.rete=campi.rete.value;if(campi.apw.value)o.apw=campi.apw.value;if(campi.pin1.value||campi.pin2.value){if(campi.pin1.value!==campi.pin2.value){errato('pin2');avviso('I due PIN sono diversi');return;}o.pin=campi.pin1.value;}
 invia(o,'Impostazioni salvate');};
function esporta(){const t=JSON.stringify({formato:'centralina-1',v:cfg.v,nomi:cfg.nomi,rete:cfg.rete},null,1),a=el('a',{href:URL.createObjectURL(new Blob([t],{type:'application/json'})),download:'centralina-impostazioni.json'});a.click();setTimeout(()=>URL.revokeObjectURL(a.href),5000);}
async function importa(f){let j;try{j=JSON.parse(await f.files[0].text());}catch(e){}f.value='';if(!j||j.formato!=='centralina-1'||typeof j.v!=='object'){avviso('Il file non è una copia valida');return;}
 if(!await finestra('Importare le impostazioni?','I valori attuali vengono sostituiti. Password, PIN e numeri restano quelli di adesso.',false,'Importa'))return;
 const o={};for(const k in cfg.v)if(Number.isInteger(j.v[k]))o[k]=j.v[k];if(Array.isArray(j.nomi))j.nomi.slice(0,6).forEach((n,i)=>o['zn'+i]=String(n));if(typeof j.rete==='string')o.rete=j.rete;invia(o,'Impostazioni importate');}
async function fabbrica(){if(!await finestra('Ripristino di fabbrica','Cancella impostazioni, numeri, password, PIN e registro. Poi tornano i valori di serie.',false,'Cancella tutto'))return;const r=await api('/api/fabbrica',{conferma:'RIPRISTINA'},'PIN per il ripristino');if(r)avviso('Ripristino fatto: la centralina si riavvia');}

// ---- prove
const PROVE=[['tele','Telecomando','Ascolta','Premi il telecomando entro 30 s: la pressione viene solo contata','v-tele'],['sirena','Sirena','Prova','Uno squillo'],['led','LED','Prova','Acceso per 3 s'],['frecce','Frecce','Prova','Tre lampeggi'],['sms','SMS di prova','Invia','A tutti i numeri salvati','v-sms'],['gps','GPS','Accendi','','v-gps'],['sensore','Sensore di movimento','Azzera','','v-mov'],['blocco','Blocco motore','Prova','','v-blo']];
for(const[c,t,b,n,id]of PROVE){const k=el('button',{textContent:b,onclick:()=>comando('prova',c,'PIN per le prove')});k.dataset.prova=c;$('prove').append(el('div',{className:'prova'},el('span',{textContent:t}),k,el('small',{id:id||'v-'+c,textContent:n})));}
let teleDa=null,ascPrima=false;
function aggiornaProve(){const s=S;if(s.ascolta&&!ascPrima)teleDa=s.tele;ascPrima=s.ascolta;
 $('v-tele').textContent=s.ascolta?'In ascolto: premi il telecomando':teleDa!==null&&s.tele>teleDa?'Ricevuto':teleDa!==null?'Non ricevuto':'Premi il telecomando entro 30 s: la pressione viene solo contata';
 $('v-sms').textContent=s.modem.coda?'In coda: '+s.modem.coda:'A tutti i numeri salvati';$('v-gps').textContent=s.gps.on?(s.gps.ok?'Acceso, posizione '+s.gps.lat.toFixed(5)+', '+s.gps.lon.toFixed(5):'Acceso, in ricerca dei satelliti'):'Spento. La prova lo accende per 3 minuti';
 $('v-mov').textContent=s.mov.ok?'Inclinazione '+(s.mov.g/10).toFixed(1).replace('.',',')+' gradi, vibrazione '+s.mov.v+' millesimi di g':'Sensore non trovato';
 $('v-blo').textContent=s.prova?'In prova: si rilascia da solo entro 5 s':s.quadro?'Quadro acceso: spegnilo per fare la prova':'Solo a quadro spento, si rilascia da solo dopo 5 s';const b=document.querySelector('[data-prova=blocco]');b.disabled=b.disabled||s.quadro||s.officina;}

// ---- comandi e menu
$('grande').onclick=()=>S.stato||S.attesa?comando('disinserisci',undefined,'PIN per disinserire'):comando('inserisci');
$('b-sirena').onclick=()=>comando('sirena',undefined,'PIN per fermare la sirena');$('b-trova').onclick=()=>comando('trovami');$('b-tragh').onclick=()=>comando('traghetto');
$('b-off').onclick=()=>comando('officina',1,'PIN per il modo officina');$('riattiva').onclick=()=>comando('officina',0,'PIN per riattivare');
function vai(p){pag=p;for(const x of['auto','imp','prove','reg'])$('p-'+x).hidden=x!==p;for(const b of document.querySelectorAll('nav button'))b.dataset.p===p?b.setAttribute('aria-current','page'):b.removeAttribute('aria-current');scrollTo(0,0);if(p==='reg')registro();if(p==='imp')impostazioni();}
for(const b of document.querySelectorAll('nav button'))b.onclick=()=>vai(b.dataset.p);
aggiorna();setInterval(()=>{if(!document.hidden)aggiorna();persa();},1000);
</script></body></html>)PAGINA";
