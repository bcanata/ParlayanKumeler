#pragma once

static const char HTML_PAGE[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Parlayan Kumeler</title>
<style>
*{box-sizing:border-box;margin:0;padding:0;-webkit-tap-highlight-color:transparent;}
body{font-family:system-ui,sans-serif;background:#0f0f14;color:#e8e8f0;min-height:100vh;display:flex;flex-direction:column;align-items:center;}
h1{font-size:1.3rem;font-weight:700;letter-spacing:.04em;padding:1rem 0 .5rem;color:#c8b8ff;}
.tabs{display:flex;gap:0;border-radius:10px;overflow:hidden;background:#1e1e2e;margin-bottom:1rem;}
.tab{padding:.55rem 1.4rem;cursor:pointer;font-size:.9rem;font-weight:600;color:#888;border:none;background:none;transition:background .15s,color .15s;}
.tab.active{background:#5b4fcf;color:#fff;}
.panel{display:none;width:100%;max-width:420px;padding:0 .75rem;}
.panel.active{display:flex;flex-direction:column;align-items:center;gap:.75rem;}

/* SVG Venn */
.venn-wrap{width:100%;max-width:340px;position:relative;}
.venn-wrap svg{width:100%;height:auto;display:block;}
.region{fill:#2a2a3e;transition:fill .25s;}
.region.lit{fill:#7b68ee;opacity:.85;}
.circle-border{fill:none;stroke:#5555aa;stroke-width:1.5;opacity:.4;}
.label{font-size:13px;font-weight:700;fill:#aaa;}

/* Formula display */
.formula-display{width:100%;background:#1a1a28;border-radius:10px;padding:.65rem 1rem;font-size:1.1rem;min-height:2.5rem;letter-spacing:.05em;color:#ddd;border:1px solid #333;word-break:break-all;}
.formula-display.error{border-color:#e05;}
.error-msg{color:#e05;font-size:.8rem;align-self:flex-start;}

/* Keyboard */
.keyboard{width:100%;display:grid;grid-template-columns:repeat(3,1fr);gap:.4rem;}
.keyboard .btn{padding:.8rem .2rem;font-size:1.2rem;border:none;border-radius:10px;cursor:pointer;font-weight:600;transition:transform .1s,background .15s;}
.keyboard .btn:active{transform:scale(.93);}
.btn-var{background:#2d3561;color:#9eb4ff;}
.btn-op{background:#2a2a3e;color:#c8b8ff;}
.btn-action{background:#1a1a28;color:#888;font-size:.9rem;}
.btn-run{background:#5b4fcf;color:#fff;font-size:.95rem;}
.btn-clear-all{background:#2c1a1a;color:#e05;font-size:.85rem;}
.wide{grid-column:span 2;}

/* Quiz panel */
.quiz-status{font-size:.85rem;color:#888;align-self:flex-start;}
.quiz-prompt{font-size:.95rem;color:#ccc;text-align:center;min-height:1.4rem;}
.choices{width:100%;display:flex;flex-direction:column;gap:.5rem;}
.choice-btn{width:100%;padding:.85rem 1rem;border:2px solid #333;border-radius:12px;background:#1e1e2e;color:#ddd;font-size:1rem;cursor:pointer;text-align:left;transition:border-color .15s,background .15s;}
.choice-btn:active{transform:scale(.98);}
.choice-btn.correct{border-color:#4caf50;background:#1a2e1a;color:#7dff85;}
.choice-btn.wrong{border-color:#e05;background:#2e1a1a;color:#ff7070;}
.choice-label{font-weight:700;color:#888;margin-right:.5rem;}
.btn-new{padding:.7rem 2rem;background:#5b4fcf;color:#fff;border:none;border-radius:10px;font-size:.95rem;font-weight:600;cursor:pointer;}
.result-msg{font-size:1rem;font-weight:700;min-height:1.4rem;text-align:center;}
.result-msg.ok{color:#4caf50;}
.result-msg.fail{color:#e05;}
.diff-row{display:flex;gap:.5rem;align-self:center;}
.diff-btn{padding:.4rem .8rem;border:none;border-radius:8px;cursor:pointer;font-size:.8rem;font-weight:600;background:#2a2a3e;color:#888;}
.diff-btn.active{background:#5b4fcf;color:#fff;}
</style>
</head>
<body>
<h1>Parlayan Kumeler</h1>
<div class="tabs">
  <button class="tab active" onclick="switchTab('free')">Serbest Mod</button>
  <button class="tab" onclick="switchTab('quiz')">Quiz Modu</button>
</div>

<!-- FREE MODE -->
<div id="panel-free" class="panel active">
  <div class="venn-wrap">
    <svg viewBox="0 0 300 220" xmlns="http://www.w3.org/2000/svg">
      <defs>
        <clipPath id="ca"><circle cx="120" cy="100" r="80"/></clipPath>
        <clipPath id="cb"><circle cx="180" cy="100" r="80"/></clipPath>
        <clipPath id="cc"><circle cx="150" cy="155" r="80"/></clipPath>
        <clipPath id="cab"><circle cx="120" cy="100" r="80"/></clipPath>
        <clipPath id="cac"><circle cx="120" cy="100" r="80"/></clipPath>
        <clipPath id="cbc"><circle cx="180" cy="100" r="80"/></clipPath>
      </defs>
      <!-- region 0: only A -->
      <path id="r0" class="region" d="M 40 100 a80,80 0 1,1 160,0 a80,80 0 1,1 -160,0"
        clip-path="url(#r0clip)"/>
      <!-- We use SVG path compositing trick via rect+clipPath approach — simpler: just use circles with mix-blend-mode -->
      <!-- Rebuild with a simpler approach: draw 7 named ellipses with clip-path intersection -->
      <!-- Actually easiest: JS-colored circle fills via blend modes -->
    </svg>
  </div>

  <!-- Better Venn: pure SVG with JS-driven fills -->
  <div class="venn-wrap" id="vennContainer" style="margin-top:-.5rem;"></div>

  <div id="formulaDisplay" class="formula-display" style="color:#555;">Formul girin...</div>
  <div id="errorMsg" class="error-msg" style="display:none;"></div>

  <div class="keyboard">
    <button class="btn btn-var" onclick="addTok('A')">A</button>
    <button class="btn btn-var" onclick="addTok('B')">B</button>
    <button class="btn btn-var" onclick="addTok('C')">C</button>
    <button class="btn btn-op" onclick="addTok('UNION')">&#x222A;</button>
    <button class="btn btn-op" onclick="addTok('INTER')">&#x2229;</button>
    <button class="btn btn-op" onclick="addTok('DIFF')">&#x2212;</button>
    <button class="btn btn-op" id="btnCompl" onclick="addTok('COMPL')">&#x2032;</button>
    <button class="btn btn-op" onclick="addTok('LPAREN')">(</button>
    <button class="btn btn-op" onclick="addTok('RPAREN')">)</button>
    <button class="btn btn-action" onclick="backspace()">&#x232B; Sil</button>
    <button class="btn btn-action btn-clear-all" onclick="clearAll()">Temizle</button>
    <button class="btn btn-run" onclick="runFormula()">&#x2713; Cal</button>
  </div>
</div>

<!-- QUIZ MODE -->
<div id="panel-quiz" class="panel">
  <div class="venn-wrap" id="vennContainerQ" style="margin-top:-.5rem;"></div>

  <div class="diff-row">
    <button class="diff-btn active" id="d0" onclick="setDiff(0)">Kolay</button>
    <button class="diff-btn" id="d1" onclick="setDiff(1)">Orta</button>
    <button class="diff-btn" id="d2" onclick="setDiff(2)">Zor</button>
  </div>
  <div class="quiz-status" id="scoreDisplay">Dogru: 0 / Toplam: 0</div>
  <div class="quiz-prompt" id="quizPrompt">LED deseni hangi formule esit?</div>
  <div class="choices" id="choicesDiv"></div>
  <div class="result-msg" id="resultMsg"></div>
  <button class="btn-new" onclick="newQuestion()">Yeni Soru &#x25B6;</button>
</div>

<script>
// ===== SVG Venn diagram (inline, JS-built) =====
const VENN_W = 320, VENN_H = 230;
const CX = [120,200,160], CY = [95,95,155], R = 80;

function buildVenn(containerId) {
  const ns = 'http://www.w3.org/2000/svg';
  const svg = document.createElementNS(ns,'svg');
  svg.setAttribute('viewBox',`0 0 ${VENN_W} ${VENN_H}`);
  svg.style.width='100%'; svg.style.display='block';

  const defs = document.createElementNS(ns,'defs');
  // clip paths for each circle
  [0,1,2].forEach(i=>{
    const cp = document.createElementNS(ns,'clipPath');
    cp.id = `vcp${containerId}${i}`;
    const c = document.createElementNS(ns,'circle');
    c.setAttribute('cx',CX[i]); c.setAttribute('cy',CY[i]); c.setAttribute('r',R);
    cp.appendChild(c); defs.appendChild(cp);
  });
  svg.appendChild(defs);

  // 7 regions: draw rect full-size clipped by the defining sets
  // Region = intersection of some circles, minus others
  // We layer them: draw colored rects clipped to the correct circles
  // Simple: use foreignObject trick... actually just colored circles with blend
  // Simplest reliable: draw 7 layered rects, each clipped to 1 circle, with multiply blend
  // Instead, use JS pixel approach? No — use SVG circles with mix-blend-mode:screen on dark bg.

  // Draw circle fills as colored regions with screen blend
  const colors = ['#7b68ee','#5ba0ee','#ee8b5b'];
  [0,1,2].map((i)=>{
    const rect = document.createElementNS(ns,'rect');
    rect.setAttribute('x',0);rect.setAttribute('y',0);
    rect.setAttribute('width',VENN_W);rect.setAttribute('height',VENN_H);
    rect.setAttribute('fill',colors[i]);
    rect.setAttribute('clip-path',`url(#vcp${containerId}${i})`);
    rect.style.mixBlendMode='screen';
    rect.style.opacity='0';
    rect.dataset.circleIndex = i;
    rect.id = `vcirc${containerId}${i}`;
    svg.appendChild(rect);
  });

  // Circle borders
  [0,1,2].forEach(i=>{
    const c = document.createElementNS(ns,'circle');
    c.setAttribute('cx',CX[i]);c.setAttribute('cy',CY[i]);c.setAttribute('r',R);
    c.setAttribute('fill','none');c.setAttribute('stroke','#6655cc');
    c.setAttribute('stroke-width','1.5');c.setAttribute('opacity','.5');
    svg.appendChild(c);
  });

  // Labels
  [['A',68,55],['B',222,55],['C',152,210]].forEach(([l,x,y])=>{
    const t = document.createElementNS(ns,'text');
    t.setAttribute('x',x);t.setAttribute('y',y);
    t.setAttribute('text-anchor','middle');
    t.setAttribute('font-size','15');t.setAttribute('font-weight','700');
    t.setAttribute('fill','#9988ff');
    t.textContent=l; svg.appendChild(t);
  });

  const container = document.getElementById(containerId);
  container.innerHTML='';
  container.appendChild(svg);
}

// Update venn circles based on region bitmask
// regions[i] = 1 if region i is lit
// Map region bits to which circles are active:
// region 0 (onlyA) → A on; region 3 (A∩B) → A+B on; etc.
// We light circles that participate in ANY lit region
function updateVennCircles(containerId, mask) {
  // Determine per-circle opacity: light if that circle contributes to any lit region
  // Circle A (0): regions 0,3,4,6 → bits 0,3,4,6
  // Circle B (1): regions 1,3,5,6 → bits 1,3,5,6
  // Circle C (2): regions 2,4,5,6 → bits 2,4,5,6
  const A_BITS = (1<<0)|(1<<3)|(1<<4)|(1<<6);
  const B_BITS = (1<<1)|(1<<3)|(1<<5)|(1<<6);
  const C_BITS = (1<<2)|(1<<4)|(1<<5)|(1<<6);
  const opacities = [
    (mask & A_BITS) ? '0.55' : '0',
    (mask & B_BITS) ? '0.55' : '0',
    (mask & C_BITS) ? '0.55' : '0',
  ];
  [0,1,2].forEach(i=>{
    const el = document.getElementById(`vcirc${containerId}${i}`);
    if (el) el.style.opacity = opacities[i];
  });
}

// ===== Formula keyboard =====
let tokens = [];
const SYMS = {A:'A',B:'B',C:'C',UNION:'∪',INTER:'∩',DIFF:'−',COMPL:'′',LPAREN:'(',RPAREN:')'};

function addTok(t) {
  tokens.push(t);
  renderFormula();
}
function backspace() {
  tokens.pop();
  renderFormula();
}
function clearAll() {
  tokens=[];
  renderFormula();
  setError('');
  clearLEDs();
}
function renderFormula() {
  const d = document.getElementById('formulaDisplay');
  if(tokens.length===0){d.textContent='Formul girin...';d.style.color='#555';}
  else{d.textContent=tokens.map(t=>SYMS[t]||t).join(' ');d.style.color='#ddd';}
}
function setError(msg) {
  const e = document.getElementById('errorMsg');
  const d = document.getElementById('formulaDisplay');
  if(msg){e.textContent=msg;e.style.display='block';d.classList.add('error');}
  else{e.style.display='none';d.classList.remove('error');}
}

async function runFormula() {
  if(tokens.length===0) return;
  setError('');
  try {
    const r = await fetch('/api/formula',{method:'POST',headers:{'Content-Type':'application/json'},
      body:JSON.stringify({tokens})});
    const j = await r.json();
    if(j.error){setError(j.error);return;}
    updateVennCircles('vennContainer', j.mask);
  } catch(e){setError('Baglanti hatasi');}
}

async function clearLEDs() {
  await fetch('/api/clear',{method:'POST'});
  updateVennCircles('vennContainer',0);
  updateVennCircles('vennContainerQ',0);
}

// ===== Quiz =====
let currentDiff = 0;
let currentId = null;
let currentCorrect = null;
let answered = false;
let score=0, total=0;

function setDiff(d) {
  currentDiff=d;
  [0,1,2].forEach(i=>{
    document.getElementById('d'+i).classList.toggle('active',i===d);
  });
}

async function newQuestion() {
  document.getElementById('resultMsg').textContent='';
  document.getElementById('resultMsg').className='result-msg';
  const choicesDiv = document.getElementById('choicesDiv');
  choicesDiv.innerHTML='<div style="color:#666;text-align:center;padding:1rem;">Yukleniyor...</div>';
  answered = false;

  try {
    const r = await fetch('/api/quiz/new',{method:'POST',headers:{'Content-Type':'application/json'},
      body:JSON.stringify({difficulty:currentDiff})});
    const j = await r.json();
    if(j.error){choicesDiv.innerHTML='<div style="color:#e05">'+j.error+'</div>';return;}
    currentId = j.id;
    updateVennCircles('vennContainerQ', j.mask);

    const labels=['A','B','C','D'];
    choicesDiv.innerHTML='';
    j.choices.forEach((ch,i)=>{
      const btn = document.createElement('button');
      btn.className='choice-btn';
      btn.innerHTML=`<span class="choice-label">${labels[i]})</span>${ch.display}`;
      btn.onclick=()=>sendAnswer(i,btn);
      choicesDiv.appendChild(btn);
    });
  } catch(e){choicesDiv.innerHTML='<div style="color:#e05">Baglanti hatasi</div>';}
}

async function sendAnswer(choice, btn) {
  if(answered) return;
  answered = true;
  try {
    const r = await fetch('/api/quiz/answer',{method:'POST',headers:{'Content-Type':'application/json'},
      body:JSON.stringify({id:currentId,choice})});
    const j = await r.json();
    const btns = document.querySelectorAll('.choice-btn');
    const labels=['A','B','C','D'];

    total++;
    if(j.correct){
      score++;
      btn.classList.add('correct');
      document.getElementById('resultMsg').textContent='Dogru! ';
      document.getElementById('resultMsg').className='result-msg ok';
    } else {
      btn.classList.add('wrong');
      btns[j.correctIndex].classList.add('correct');
      document.getElementById('resultMsg').textContent='Yanlis. Dogru: '+labels[j.correctIndex];
      document.getElementById('resultMsg').className='result-msg fail';
    }
    document.getElementById('scoreDisplay').textContent=`Dogru: ${score} / Toplam: ${total}`;
  } catch(e){}
}

// ===== Tab switching =====
function switchTab(name) {
  document.querySelectorAll('.tab').forEach((t,i)=>{
    t.classList.toggle('active',['free','quiz'][i]===name);
  });
  document.querySelectorAll('.panel').forEach(p=>{
    p.classList.toggle('active',p.id==='panel-'+name);
  });
}

// ===== Init =====
buildVenn('vennContainer');
buildVenn('vennContainerQ');
</script>
</body>
</html>
)rawhtml";
