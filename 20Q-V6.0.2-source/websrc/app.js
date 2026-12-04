(() => {
  'use strict';
  const D = window.Q20_DATA;
  const L = window.Q20_LAYOUT;
  const E = window.Q20Engine.createEngine(D);
  const TN = D.targetCount;
  const S = D.strings;
  const LABEL = Object.fromEntries(D.responses.map((r) => [r.code, r.label]));
  const SIDE = Object.fromEntries(Object.entries(E.RESPONSES).map(([c, r]) => [c, r.side]));
  const GUESS_LABEL = { right: S.right, wrong: S.wrong, close: S.close };
  const name = (ti) => D.targets[ti].text;
  const qtext = (qi) => D.questions[qi].text + '?';
  const fmt = (n) => n.toLocaleString('en-US');
  const $ = (id) => document.getElementById(id);

  function h(tag, props, ...kids) {
    const el = document.createElement(tag);
    if (props) for (const [k, v] of Object.entries(props)) {
      if (v == null || v === false) continue;
      if (k === 'class') el.className = v;
      else if (k === 'style') el.style.cssText = v;
      else if (k.startsWith('on')) el.addEventListener(k.slice(2), v);
      else el.setAttribute(k, v === true ? '' : v);
    }
    for (const kid of kids.flat()) if (kid != null && kid !== false) el.append(kid);
    return el;
  }

  function kbPhrase(f) {
    return ((f & 2) ? 'strong ' : 'weak ') + ((f & 1) ? 'yes' : 'no');
  }

  // ------------------------------------------------------------------
  // Timeline (time travel)
  // timeline[i] is the state after i events; cursor points at the one shown.
  // ------------------------------------------------------------------
  let timeline = [E.initial()];
  let cursor = 0;
  let tracked = -1;
  let paintQ = -1;           // question being previewed on the map (hover)
  const cur = () => timeline[cursor];

  function sameEvent(a, b) {
    return a && b && a.type === b.type && a.code === b.code && a.result === b.result;
  }

  function act(ev) {
    const s = cur();
    const next = E.step(s, ev);
    if (!next) return false;
    const fut = timeline[cursor + 1];
    if (fut && sameEvent(fut.events[cursor], next.events[cursor])) {
      cursor++; // same as the existing future: just move forward, keep the branch
    } else {
      timeline = timeline.slice(0, cursor + 1);
      timeline.push(next);
      cursor++;
    }
    render();
    return true;
  }

  function goTo(i) {
    const c = Math.max(0, Math.min(timeline.length - 1, i));
    if (c === cursor) return;
    cursor = c;
    render();
  }

  function newGame() {
    timeline = [timeline[0]];
    cursor = 0;
    render();
  }

  // URL hash: answers as their response code (Y, N, P…), guess feedback as r/w/c.
  function encodeEvents(events) {
    return events.map((e) => (e.type === 'answer' ? e.code : e.result[0])).join('');
  }
  function decodeInto(str) {
    let s = E.initial();
    const tl = [s];
    for (const ch of str) {
      const ev = /[a-z]/.test(ch)
        ? { type: 'guess', result: { r: 'right', w: 'wrong', c: 'close' }[ch] }
        : { type: 'answer', code: ch };
      const n = E.step(s, ev);
      if (!n) break;
      tl.push((s = n));
    }
    return tl;
  }
  function saveHash() {
    const p = new URLSearchParams();
    const g = encodeEvents(timeline[timeline.length - 1].events);
    if (g) p.set('g', g);
    if (cursor !== timeline.length - 1) p.set('at', String(cursor));
    if (tracked >= 0) p.set('t', String(D.targets[tracked].id));
    const str = p.toString();
    const url = location.pathname + location.search + (str ? '#' + str : '');
    if (url !== location.pathname + location.search + location.hash) history.replaceState(null, '', url);
  }
  function loadHash() {
    const p = new URLSearchParams(location.hash.slice(1));
    timeline = decodeInto(p.get('g') || '');
    const at = p.has('at') ? parseInt(p.get('at'), 10) : NaN;
    cursor = Number.isFinite(at) ? Math.max(0, Math.min(timeline.length - 1, at)) : timeline.length - 1;
    const tid = parseInt(p.get('t'), 10);
    tracked = Number.isFinite(tid) ? D.targets.findIndex((t) => t.id === tid) : -1;
    trackInput.value = tracked >= 0 ? name(tracked) : '';
  }

  // ------------------------------------------------------------------
  // Text input parsing
  // ------------------------------------------------------------------
  const ALIASES = {
    Y: ['yes', 'y', 'yeah', 'yep', 'yup', 'ya', 'yea', 'sure', 'definitely', 'absolutely'],
    N: ['no', 'n', 'nope', 'nah', 'never', 'not at all'],
    U: ['unknown', 'u', '?', 'idk', 'dunno', 'dont know', 'not sure', 'no idea'],
    P: ['probably', 'p', 'prob', 'likely', 'probs'],
    D: ['doubtful', 'd', 'unlikely', 'doubt it', 'probably not'],
    S: ['sometimes', 's', 'occasionally'],
    R: ['rarely', 'r', 'seldom', 'hardly ever', 'hardly'],
    W: ['usually', 'w', 'often', 'mostly', 'generally', 'normally'],
    K: ['depends', 'k', 'it depends'],
    I: ['irrelevant', 'i', 'n/a', 'na', 'doesnt matter'],
    T: ['partly', 't', 'partially', 'kind of', 'kinda', 'sort of', 'sorta', 'somewhat', 'a bit'],
    B: ['maybe', 'b', 'perhaps', 'possibly', 'could be'],
  };
  const GUESS_ALIASES = {
    right: ['right', 'yes', 'y', 'yeah', 'yep', 'yup', 'correct', 'got it', 'r'],
    wrong: ['wrong', 'no', 'n', 'nope', 'nah', 'w', 'incorrect'],
    close: ['close', 'c', 'almost', 'nearly', 'close enough', 'sort of', 'kinda'],
  };
  const COMMANDS = {
    undo: ['back', 'undo', 'oops', 'prev'],
    redo: ['forward', 'fwd', 'redo', 'next'],
    new: ['new', 'new game', 'restart', 'reset', 'again', 'play again'],
  };
  const norm = (t) => {
    const s = t.toLowerCase().replace(/[’']/g, '').replace(/\s+/g, ' ').trim();
    return s === '?' ? s : s.replace(/[.!?]+$/, '').trim();
  };
  function lookup(table, s) {
    for (const [k, list] of Object.entries(table)) if (list.includes(s)) return k;
    if (s.length >= 2) {
      const hits = Object.entries(table).filter(([, list]) => list[0].startsWith(s));
      if (hits.length === 1) return hits[0][0];
    }
    return null;
  }
  // Returns { label, run } or null.
  function parseInput(text) {
    const s = norm(text);
    if (!s) return null;
    const st = cur();
    if (st.phase === 'question') {
      const code = lookup(ALIASES, s);
      if (code) return { label: `answer “${LABEL[code]}”`, run: () => act({ type: 'answer', code }) };
    } else if (st.phase === 'guess') {
      const r = lookup(GUESS_ALIASES, s);
      if (r) return { label: `say “${GUESS_LABEL[r]}”`, run: () => act({ type: 'guess', result: r }) };
    }
    const cmd = lookup(COMMANDS, s);
    if (cmd === 'undo') return { label: 'step back in time', run: () => goTo(cursor - 1) };
    if (cmd === 'redo') return { label: 'step forward in time', run: () => goTo(cursor + 1) };
    if (cmd === 'new') return { label: 'start a new game', run: newGame };
    if (st.phase === 'won' || st.phase === 'stumped') {
      if (['y', 'yes', 'ok', 'sure'].includes(s)) return { label: 'start a new game', run: newGame };
    }
    return null;
  }

  // ------------------------------------------------------------------
  // Game window
  // ------------------------------------------------------------------
  const answerInput = $('answer-input');
  const answerHint = $('answer-hint');
  const qCard = $('q-card');
  const qExpect = h('p', { class: 'track-info', hidden: true });
  qCard.after(qExpect);

  function defaultHint() {
    const ph = cur().phase;
    if (ph === 'question') return 'Shortcuts: y · n · ? · p(robably) · d(oubtful) · s · r · w · maybe…  (“back” to undo)';
    if (ph === 'guess') return 'Type right, wrong, or close.';
    return 'Type “new” to play again, or “back” to rewind.';
  }
  function updateHint() {
    const v = answerInput.value;
    answerHint.className = 'answer-hint';
    if (!v.trim()) { answerHint.textContent = defaultHint(); return; }
    const p = parseInput(v);
    if (p) { answerHint.textContent = `↵ Enter to ${p.label}`; answerHint.classList.add('ok'); }
    else { answerHint.textContent = 'Hmm, I don’t understand that answer.'; answerHint.classList.add('bad'); }
  }
  answerInput.addEventListener('input', updateHint);
  $('answer-form').addEventListener('submit', (e) => {
    e.preventDefault();
    const p = parseInput(answerInput.value);
    if (!p) { updateHint(); return; }
    answerInput.value = '';
    p.run();
    updateHint();
  });

  function renderGame(s) {
    const turn = s.turn;
    const bonus = turn >= E.MAX_TURNS;
    $('q-number').textContent = s.phase === 'question' ? `Question ${turn + 1}` : `${turn} asked`;
    $('q-progress').firstElementChild.style.width =
      (bonus ? Math.min(100, ((turn - E.MAX_TURNS) / (E.HARD_LIMIT - E.MAX_TURNS)) * 100)
             : (turn / E.MAX_TURNS) * 100) + '%';
    const kicker = $('q-kicker'), text = $('q-text'), btns = $('answer-buttons');
    qCard.className = 'q-card ' + s.phase;
    btns.replaceChildren();
    if (s.phase === 'question') {
      kicker.textContent = turn === 0 ? 'Think of something… then answer:'
        : bonus ? `Bonus question ${turn + 1} of ${E.HARD_LIMIT}` : `Question ${turn + 1} of ${E.MAX_TURNS}`;
      text.textContent = qtext(s.question);
      for (const r of D.responses) {
        btns.append(h('button', {
          type: 'button', class: r.code === 'Y' || r.code === 'N' ? 'big' : null,
          onclick: () => act({ type: 'answer', code: r.code }),
        }, r.label));
      }
    } else if (s.phase === 'guess') {
      kicker.textContent = `After ${turn} questions…`;
      text.textContent = S.guess.replace('%s', name(s.guess)) + '.';
      for (const r of ['right', 'wrong', 'close']) {
        btns.append(h('button', {
          type: 'button', class: 'big', style: 'grid-column: span 2',
          onclick: () => act({ type: 'guess', result: r }),
        }, GUESS_LABEL[r]));
      }
    } else {
      kicker.textContent = s.phase === 'won' ? `🎉 Got it in ${turn} questions` : `${turn} questions and still no luck`;
      text.textContent = s.phase === 'won' ? `I win! It was ${name(s.guess)}.` : 'You stumped me! You win.';
      if (s.phase === 'won') {
        const msg = `20Q correctly guessed "${name(s.guess)}" in ${turn} questions`;
        // ?r= lets the server pick this thing's share card; the hash replays the game.
        const link = () => `${location.origin}${location.pathname}?r=${D.targets[s.guess].id}-${turn}${location.hash}`;
        const share = (base) => () => {
          const url = base === 'bsky'
            ? 'https://bsky.app/intent/compose?text=' + encodeURIComponent(`${msg}\n${link()}`)
            : 'https://twitter.com/intent/tweet?text=' + encodeURIComponent(msg) + '&url=' + encodeURIComponent(link());
          window.open(url, '_blank', 'noopener');
        };
        const third = { type: 'button', class: 'big share', style: 'grid-column: span 2' };
        btns.append(
          h('button', { ...third, onclick: (e) => copyText(link(), e.currentTarget) }, 'Copy link'),
          h('button', { ...third, onclick: share('bsky') }, 'Share on Bluesky'),
          h('button', { ...third, onclick: share('twitter') }, 'Share on Twitter'));
      }
      btns.append(h('button', { type: 'button', class: 'wide', onclick: newGame }, 'New game'));
    }
    $('st-phase').textContent = { question: 'Asking', guess: 'Guessing', won: 'I won', stumped: 'You won' }[s.phase];
    $('st-inplay').textContent = `${fmt(s.inPlay)} in play`;
    $('st-leader').textContent = s.answers.length ? `Leader: ${name(s.ranking[0])}` : 'Leader: —';

    if (tracked >= 0 && s.phase === 'question') {
      qExpect.hidden = false;
      qExpect.textContent = `🧭 For “${name(tracked)}” the brain expects: ${kbPhrase(E.flags(tracked, s.question))}`;
    } else qExpect.hidden = true;
    if (document.activeElement !== answerInput || !answerInput.value) updateHint();
  }

  // ------------------------------------------------------------------
  // Brain map (canvas)
  // ------------------------------------------------------------------
  const canvas = $('map');
  const ctx = canvas.getContext('2d');
  const wrap = $('map-wrap');
  const tip = $('map-tip');
  const paintBox = $('paint-split');
  const PAD = 14;
  let cssW = 0, cssH = 0, scale = 1, offX = 0, offY = 0;
  const px = new Float32Array(TN), py = new Float32Array(TN);
  const STRIDE = 5; // r, R, G, B, A
  let disp = new Float32Array(TN * STRIDE), from = null, to = null, anim = null;
  let order = Array.from({ length: TN }, (_, i) => i);
  let labels = [];
  let hover = -1;

  const C = {
    neutral: [52, 101, 204, 0.55],
    dead: [170, 170, 170, 0.32],
    alive: [40, 96, 214],
    active: [255, 145, 0, 0.95],
    leader: [222, 45, 20, 1],
    rejected: [110, 0, 0, 0.9],
    syes: [24, 150, 40], wyes: [135, 205, 125], wno: [240, 150, 150], sno: [205, 30, 30],
  };

  function legend(mode) {
    const items = mode === 'split'
      ? [['strong yes', C.syes], ['weak yes', C.wyes], ['weak no', C.wno], ['strong no', C.sno]]
      : [['ruled out', C.dead], ['possible', C.alive], ['shortlist', C.active], ['leader', C.leader], ['guessed wrong', C.rejected]];
    $('legend').replaceChildren(...items.map(([t, c]) =>
      h('span', null, h('i', { style: `background:rgb(${c[0]},${c[1]},${c[2]})` }), t)));
  }

  function layoutMap() {
    const maximized = wrap.closest('.window').classList.contains('maximized');
    const aspect = (L.height + 2 * PAD) / (L.width + 2 * PAD);
    let w = wrap.clientWidth;
    let hgt = w * aspect;
    if (maximized) {
      const availH = wrap.clientHeight;
      if (hgt > availH) { hgt = availH; w = hgt / aspect; }
    }
    if (w < 10) return;
    cssW = w; cssH = hgt;
    const dpr = window.devicePixelRatio || 1;
    canvas.style.width = w + 'px';
    canvas.style.height = hgt + 'px';
    canvas.width = Math.round(w * dpr);
    canvas.height = Math.round(hgt * dpr);
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    scale = Math.min((w - 2 * PAD) / L.width, (hgt - 2 * PAD) / L.height);
    offX = (w - L.width * scale) / 2;
    offY = (hgt - L.height * scale) / 2;
    for (let i = 0; i < TN; i++) {
      px[i] = offX + L.xy[2 * i] * scale;
      py[i] = offY + L.xy[2 * i + 1] * scale;
    }
    drawMap();
  }

  function mapTarget(s) {
    const out = new Float32Array(TN * STRIDE);
    const q = paintQ >= 0 ? paintQ : (paintBox.checked && s.phase === 'question' ? s.question : -1);
    const started = s.answers.length > 0;
    const activeW = new Map(started ? s.active.map((a) => [a.ti, a.weight]) : []);
    const topW = Math.max(1, ...activeW.values());
    let lo = Infinity, hi = -Infinity;
    for (let t = 0; t < TN; t++) if (s.alive[t]) { lo = Math.min(lo, s.total[t]); hi = Math.max(hi, s.total[t]); }
    const span = Math.max(1, hi - lo);
    const leader = started ? (s.phase === 'guess' || s.phase === 'won' ? s.guess : s.ranking[0]) : -1;
    const layer = new Uint8Array(TN);
    const zoom = Math.max(0.7, Math.min(1.6, scale * 1.6));

    for (let t = 0; t < TN; t++) {
      let r, c;
      if (s.rejected.has(t)) { r = 3.2; c = C.rejected; layer[t] = 3; }
      else if (!started) { r = 2.1; c = C.neutral; layer[t] = 1; }
      else if (activeW.has(t)) {
        const k = Math.max(0, activeW.get(t)) / topW;
        r = 3.4 + 4.6 * k;
        c = t === leader ? C.leader : C.active;
        layer[t] = t === leader ? 5 : 4;
      } else if (s.alive[t]) {
        const k = (s.total[t] - lo) / span;
        r = 1.9 + 1.4 * k; c = [...C.alive, 0.25 + 0.6 * k]; layer[t] = 2;
      } else { r = 1.5; c = C.dead; layer[t] = 0; }

      if (q >= 0 && !s.rejected.has(t)) {
        const f = E.flags(t, q);
        const base = (f & 1) ? ((f & 2) ? C.syes : C.wyes) : ((f & 2) ? C.sno : C.wno);
        c = [base[0], base[1], base[2], (s.alive[t] || !started) ? 0.9 : 0.22];
        if (!started) r = 2.3;
      }
      const o = t * STRIDE;
      out[o] = r * zoom; out[o + 1] = c[0]; out[o + 2] = c[1]; out[o + 3] = c[2]; out[o + 4] = c[3];
    }
    order = Array.from({ length: TN }, (_, i) => i).sort((a, b) => (layer[a] - layer[b]) || (out[a * STRIDE] - out[b * STRIDE]));

    labels = [];
    if (started) {
      const top = s.active.slice(0, 6).map((a) => a.ti);
      if (leader >= 0 && !top.includes(leader)) top.unshift(leader);
      for (const t of top) labels.push({ t, kind: t === leader ? 'leader' : 'active' });
    }
    return out;
  }

  function setMapState(s, animate) {
    to = mapTarget(s);
    if (!animate || !from && disp.every((v) => v === 0)) {
      disp = to.slice();
      anim = null;
      drawMap();
      return;
    }
    from = disp.slice();
    const t0 = performance.now(), dur = 420;
    const tick = (now) => {
      const k = Math.min(1, (now - t0) / dur);
      const e = 1 - Math.pow(1 - k, 3);
      for (let i = 0; i < disp.length; i++) disp[i] = from[i] + (to[i] - from[i]) * e;
      drawMap();
      if (k < 1) anim = requestAnimationFrame(tick); else { anim = null; from = null; }
    };
    if (anim) cancelAnimationFrame(anim);
    anim = requestAnimationFrame(tick);
  }

  function ring(t, color, extra) {
    ctx.beginPath();
    ctx.arc(px[t], py[t], disp[t * STRIDE] + extra, 0, Math.PI * 2);
    ctx.strokeStyle = color;
    ctx.lineWidth = 2;
    ctx.stroke();
  }

  function drawMap() {
    if (!cssW) return;
    ctx.clearRect(0, 0, cssW, cssH);
    const s = cur();
    for (const t of order) {
      const o = t * STRIDE;
      const r = disp[o];
      if (r <= 0.05) continue;
      ctx.fillStyle = `rgba(${disp[o + 1] | 0},${disp[o + 2] | 0},${disp[o + 3] | 0},${disp[o + 4].toFixed(3)})`;
      ctx.beginPath();
      ctx.arc(px[t], py[t], r, 0, Math.PI * 2);
      ctx.fill();
    }
    // Rejected guesses get an X.
    ctx.strokeStyle = '#fff';
    ctx.lineWidth = 1.2;
    for (const t of s.rejected) {
      const r = disp[t * STRIDE] * 0.6;
      ctx.beginPath();
      ctx.moveTo(px[t] - r, py[t] - r); ctx.lineTo(px[t] + r, py[t] + r);
      ctx.moveTo(px[t] + r, py[t] - r); ctx.lineTo(px[t] - r, py[t] + r);
      ctx.stroke();
    }

    const placed = [];
    const drawLabel = (t, color, bold) => {
      ctx.font = `${bold ? 'bold ' : ''}11px Tahoma, "Segoe UI", sans-serif`;
      const text = name(t);
      const w = ctx.measureText(text).width;
      const r = disp[t * STRIDE];
      let x = px[t] + r + 4, y = py[t] + 4;
      if (x + w > cssW - 2) x = px[t] - r - 4 - w;
      const box = [x - 2, y - 11, w + 4, 14];
      if (placed.some((b) => box[0] < b[0] + b[2] && b[0] < box[0] + box[2] && box[1] < b[1] + b[3] && b[1] < box[1] + box[3])) return;
      placed.push(box);
      ctx.lineWidth = 3;
      ctx.strokeStyle = 'rgba(255,255,255,0.92)';
      ctx.strokeText(text, x, y);
      ctx.fillStyle = color;
      ctx.fillText(text, x, y);
    };

    if (tracked >= 0) { ring(tracked, '#0a8a2a', 3); drawLabel(tracked, '#0a6b1f', true); }
    if (hover >= 0) { ring(hover, '#000', 2); drawLabel(hover, '#000', true); }
    for (const l of labels) {
      if (l.kind === 'leader') ring(l.t, 'rgba(222,45,20,0.6)', 4);
      drawLabel(l.t, l.kind === 'leader' ? '#a51c00' : '#7a4300', l.kind === 'leader');
    }
  }

  function nearest(x, y, maxD) {
    let best = -1, bd = maxD * maxD;
    for (let t = 0; t < TN; t++) {
      const dx = px[t] - x, dy = py[t] - y, d = dx * dx + dy * dy;
      if (d < bd) { bd = d; best = t; }
    }
    return best;
  }

  function showTip(t, x, y) {
    if (t < 0) { tip.hidden = true; return; }
    const s = cur();
    const status = s.rejected.has(t) ? 'guessed wrong'
      : !s.answers.length ? 'not ranked yet'
      : `#${s.rank[t] + 1} · score ${s.total[t]}${s.alive[t] ? '' : ' · ruled out'}`;
    tip.replaceChildren(h('b', null, name(t)), h('br'), status, h('br'),
      h('span', { style: 'color:#666' }, t === tracked ? 'click to stop following' : 'click to follow'));
    tip.hidden = false;
    const tw = tip.offsetWidth, th = tip.offsetHeight;
    let left = x + 12, top = y + 12;
    if (left + tw > wrap.clientWidth) left = x - tw - 12;
    if (top + th > wrap.clientHeight) top = y - th - 12;
    tip.style.left = Math.max(0, left) + 'px';
    tip.style.top = Math.max(0, top) + 'px';
  }

  function canvasPoint(e) {
    const rect = canvas.getBoundingClientRect();
    return [e.clientX - rect.left, e.clientY - rect.top, rect.left - wrap.getBoundingClientRect().left, rect.top - wrap.getBoundingClientRect().top];
  }
  canvas.addEventListener('pointermove', (e) => {
    if (e.pointerType === 'touch') return;
    const [x, y, ox, oy] = canvasPoint(e);
    const t = nearest(x, y, 14);
    if (t !== hover) { hover = t; drawMap(); }
    showTip(t, x + ox, y + oy);
    canvas.style.cursor = t >= 0 ? 'pointer' : 'default';
  });
  canvas.addEventListener('pointerleave', () => { hover = -1; tip.hidden = true; drawMap(); });
  canvas.addEventListener('click', (e) => {
    const [x, y, ox, oy] = canvasPoint(e);
    const t = nearest(x, y, e.pointerType === 'touch' ? 22 : 14);
    if (e.pointerType === 'touch') {
      // First tap shows info; second tap on the same dot follows it.
      if (t !== hover) { hover = t; drawMap(); showTip(t, x + ox, y + oy); return; }
    }
    if (t >= 0) setTracked(t === tracked ? -1 : t);
  });
  new ResizeObserver(() => layoutMap()).observe(wrap);
  paintBox.addEventListener('change', () => { render(false); });

  // ------------------------------------------------------------------
  // Tracker ("I'm thinking of…")
  // ------------------------------------------------------------------
  const trackInput = $('track-input');
  const byName = new Map();
  D.targets.forEach((t, i) => {
    const k = t.text.toLowerCase();
    if (!byName.has(k)) byName.set(k, i);
  });
  D.targets.forEach((t, i) => {
    const k = t.text.toLowerCase().replace(/^(a|an|the) /, '');
    if (!byName.has(k)) byName.set(k, i);
  });
  $('target-list').append(...[...D.targets].map((t) => t.text).sort((a, b) => a.localeCompare(b))
    .map((t) => h('option', { value: t })));
  function setTracked(t) {
    tracked = t;
    trackInput.value = t >= 0 ? name(t) : '';
    render(false);
  }
  trackInput.addEventListener('input', () => {
    const t = byName.get(trackInput.value.trim().toLowerCase());
    if (t !== undefined && t !== tracked) setTracked(t);
  });
  function fuzzyFind(v) {
    if (byName.has(v)) return byName.get(v);
    const lower = D.targets.map((t) => t.text.toLowerCase());
    const pick = (pred) => {
      let best = -1;
      lower.forEach((t, i) => { if (pred(t) && (best < 0 || t.length < lower[best].length)) best = i; });
      return best;
    };
    const bare = (t) => t.replace(/^(a|an|the) /, '');
    const v2 = bare(v);
    let t = pick((x) => bare(x).startsWith(v2));
    if (t < 0) t = pick((x) => x.includes(v2));
    return t;
  }
  trackInput.addEventListener('change', () => {
    const v = trackInput.value.trim().toLowerCase();
    if (!v) { setTracked(-1); return; }
    const t = fuzzyFind(v);
    if (t >= 0) setTracked(t);
    else trackInput.value = tracked >= 0 ? name(tracked) : '';
  });
  trackInput.addEventListener('keydown', (e) => { if (e.key === 'Enter') trackInput.blur(); });
  $('track-clear').addEventListener('click', () => setTracked(-1));

  function renderTrack(s) {
    const el = $('track-info');
    if (tracked < 0) { el.hidden = true; return; }
    el.hidden = false;
    const parts = [h('b', null, name(tracked)), ': '];
    if (s.rejected.has(tracked)) parts.push('guessed and rejected.');
    else if (!s.answers.length) parts.push('no answers yet, so everything is tied.');
    else {
      parts.push(`rank #${s.rank[tracked] + 1} of ${fmt(s.ranking.length)}, score ${s.total[tracked]} (+${s.bonus[tracked]} / −${s.penalty[tracked]})`);
      parts.push(s.alive[tracked] ? (s.active.some((a) => a.ti === tracked) ? ', on the shortlist ★.' : ', still possible.') : ', ruled out (penalty > bonus).');
    }
    const disagree = s.answers.filter((a) => a.code !== 'U' && ((E.flags(tracked, a.qi) ^ SIDE[a.code]) & 1));
    if (disagree.length) parts.push(` ${disagree.length} answer${disagree.length > 1 ? 's' : ''} disagreed with what the brain knows about it (✗ in the log).`);
    el.replaceChildren(...parts);
  }

  // ------------------------------------------------------------------
  // Suspects
  // ------------------------------------------------------------------
  function renderCands(s) {
    const prev = cursor > 0 ? timeline[cursor - 1] : null;
    const started = s.answers.length > 0;
    const activeSet = new Set(started ? s.active.map((a) => a.ti) : []);
    const top = s.ranking.slice(0, 15);
    if (tracked >= 0 && s.rank[tracked] >= 15) top.push(tracked);
    const maxScore = Math.max(1, s.total[s.ranking[0]]);
    const rows = top.map((t) => {
      let delta = '', dcls = 'delta';
      if (prev && prev.answers.length && prev.rank[t] >= 0) {
        const d = prev.rank[t] - s.rank[t];
        if (d > 0) { delta = `▲${d}`; dcls += ' up'; }
        else if (d < 0) { delta = `▼${-d}`; dcls += ' down'; }
      } else if (prev && started) { delta = 'new'; dcls += ' up'; }
      const w = started ? Math.max(0, s.total[t]) / maxScore * 100 : 0;
      return h('tr', {
        class: t === tracked ? 'highlighted' : null,
        title: t === tracked ? 'Click to stop following' : 'Click to follow on the brain map',
        onclick: () => setTracked(t === tracked ? -1 : t),
      },
        h('td', null, String(s.rank[t] + 1)),
        h('td', { class: 'name' }, (activeSet.has(t) ? '★ ' : '') + name(t)),
        h('td', { class: 'score' }, h('div', { class: 'scorebar' }, h('b', null, started ? String(s.total[t]) : '—'), started ? h('i', { style: `width:${w}%` }) : null)),
        h('td', { class: dcls }, delta));
    });
    $('cands-table').tBodies[0].replaceChildren(...rows);

    let conf = 0;
    if (started && s.active.length) {
      const sum = s.active.reduce((a, x) => a + Math.max(0, x.weight), 0);
      conf = sum > 0 ? Math.max(0, s.active[0].weight) / sum : 0;
      if (s.active.length === 1) conf = 1;
    }
    $('conf-bar').firstElementChild.style.width = (conf * 100).toFixed(0) + '%';
    $('conf-pct').textContent = (conf * 100).toFixed(0) + '%';
  }

  // ------------------------------------------------------------------
  // Crystal ball
  // ------------------------------------------------------------------
  const aheadCache = new WeakMap();
  function branchesFor(s) {
    if (aheadCache.has(s)) return aheadCache.get(s);
    let out = [];
    if (s.phase === 'question') {
      out = ['Y', 'N', 'U'].map((code) => ({ who: LABEL[code], ev: { type: 'answer', code }, ns: E.step(s, { type: 'answer', code }) }));
    } else if (s.phase === 'guess') {
      out = ['right', 'wrong', 'close'].map((r) => ({ who: GUESS_LABEL[r], ev: { type: 'guess', result: r }, ns: E.step(s, { type: 'guess', result: r }) }));
    }
    aheadCache.set(s, out);
    return out;
  }

  function renderAhead(s) {
    const box = $('ahead-branches');
    const br = branchesFor(s);
    if (!br.length) {
      box.replaceChildren(h('p', { style: 'margin:0' }, 'Game over. Scrub back through the log to explore another branch.'));
    } else {
      box.replaceChildren(...br.map(({ who, ev, ns }) => {
        let what, next;
        if (ns.phase === 'won') { what = `I win with “${name(ns.guess)}”.`; next = ''; }
        else if (ns.phase === 'stumped') { what = 'I give up — you win.'; next = ''; }
        else {
          what = `${fmt(ns.inPlay)} in play · leader “${name(ns.ranking[0])}”`;
          next = ns.phase === 'guess' ? `Then: guess “${name(ns.guess)}”` : `Next: ${qtext(ns.question)}`;
        }
        return h('div', { class: 'branch', title: 'Click to answer this way', style: 'cursor:pointer', onclick: () => act(ev) },
          h('span', { class: 'who' }, who + ' →'), h('span', { class: 'what' }, what),
          next ? h('span', { class: 'next' }, next) : null);
      }));
    }

    const qbox = $('ahead-questions');
    if (s.phase !== 'question') {
      qbox.replaceChildren(h('p', { style: 'margin:0' }, s.phase === 'guess' ? 'No question this turn: it’s making a guess.' : '—'));
      return;
    }
    qbox.replaceChildren(...s.shortlist.map((q, i) => {
      const tot = Math.max(1, q.yes + q.no);
      const row = h('div', { class: 'qrow' + (i === 0 ? ' chosen' : '') + (paintQ === q.qi ? ' painting' : '') },
        h('div', { class: 'qtext' }, qtext(q.qi)),
        h('div', { class: 'split', title: `yes ${q.yes} / no ${q.no} (split score ${q.score})` },
          h('span', { class: 'y', style: `width:${(q.yes / tot) * 100}%` }),
          h('span', { class: 'n', style: `width:${(q.no / tot) * 100}%` })));
      row.addEventListener('pointerenter', (e) => { if (e.pointerType !== 'touch') setPaint(q.qi); });
      row.addEventListener('pointerleave', (e) => { if (e.pointerType !== 'touch') setPaint(-1); });
      row.addEventListener('click', () => setPaint(paintQ === q.qi ? -1 : q.qi));
      return row;
    }));
  }
  function setPaint(q) {
    if (q === paintQ) return;
    paintQ = q;
    document.querySelectorAll('#ahead-questions .qrow').forEach((r, i) => {
      r.classList.toggle('painting', cur().shortlist[i] && cur().shortlist[i].qi === q);
    });
    legend(paintQ >= 0 || paintBox.checked ? 'split' : 'normal');
    setMapState(cur(), true);
  }

  // ------------------------------------------------------------------
  // Log
  // ------------------------------------------------------------------
  function logText(upto) {
    const lines = [];
    let n = 0;
    for (const e of timeline[upto].events) {
      if (e.type === 'answer') lines.push(`${++n} ${e.code} ${D.questions[e.qi].text}`);
      else lines.push(`${GUESS_LABEL[e.result]} ${name(e.ti)}`);
    }
    return lines.join('\n');
  }

  function renderLog() {
    const all = timeline[timeline.length - 1].events;
    const rows = [h('tr', { class: cursor === 0 ? 'highlighted' : null, onclick: () => goTo(0) },
      h('td', { class: 'n' }, '0'), h('td', null, 'Start — think of something'), h('td', { class: 'ans' }), h('td', { class: 'mark' }))];
    let n = 0;
    all.forEach((e, i) => {
      const idx = i + 1;
      const cls = [idx === cursor ? 'highlighted' : '', idx > cursor ? 'future' : ''].join(' ').trim() || null;
      let num, text, badge, mark = '', markCls = 'mark', markTitle = null;
      if (e.type === 'answer') {
        num = String(++n);
        text = qtext(e.qi);
        const side = SIDE[e.code];
        badge = h('span', { class: 'badge ' + (e.code === 'U' ? '' : side ? 'yes' : 'no') }, LABEL[e.code]);
        if (tracked >= 0 && e.code !== 'U') {
          const f = E.flags(tracked, e.qi);
          const agree = ((f ^ side) & 1) === 0;
          mark = agree ? '✓' : '✗';
          markCls += agree ? ' agree' : ' disagree';
          markTitle = `Brain thinks “${name(tracked)}” → ${kbPhrase(f)}`;
        }
      } else {
        num = '🎯';
        text = `Guess: ${name(e.ti)}`;
        badge = h('span', { class: 'badge guess' }, GUESS_LABEL[e.result]);
      }
      rows.push(h('tr', { class: cls, onclick: () => goTo(idx) },
        h('td', { class: 'n' }, num), h('td', null, text), h('td', { class: 'ans' }, badge),
        h('td', { class: markCls, title: markTitle }, mark)));
    });
    const body = $('log-table').tBodies[0];
    body.replaceChildren(...rows);
    // Keep the current row visible inside the panel (without scrolling the page).
    const panel = body.closest('.sunken-panel');
    const row = rows[cursor];
    if (row) {
      const top = row.offsetTop, bottom = top + row.offsetHeight;
      if (top < panel.scrollTop) panel.scrollTop = top - 4;
      else if (bottom > panel.scrollTop + panel.clientHeight) panel.scrollTop = bottom - panel.clientHeight + 4;
    }
    const scrub = $('scrub');
    scrub.max = String(timeline.length - 1);
    scrub.value = String(cursor);
    $('scrub-label').textContent = `${cursor}/${timeline.length - 1}`;
    $('btn-undo').disabled = cursor === 0;
    $('btn-redo').disabled = cursor === timeline.length - 1;
  }

  $('scrub').addEventListener('input', (e) => goTo(parseInt(e.target.value, 10)));
  $('btn-undo').addEventListener('click', () => goTo(cursor - 1));
  $('btn-redo').addEventListener('click', () => goTo(cursor + 1));
  $('btn-new').addEventListener('click', newGame);

  function copyLog(btn) {
    return copyText(logText(cursor) + (cursor ? '\n\n' : '') + location.href, btn);
  }
  async function copyText(text, btn) {
    try { await navigator.clipboard.writeText(text); }
    catch {
      const ta = h('textarea', { style: 'position:fixed;opacity:0' });
      ta.value = text; document.body.append(ta); ta.select(); document.execCommand('copy'); ta.remove();
    }
    if (btn) { const old = btn.textContent; btn.textContent = 'Copied!'; setTimeout(() => { btn.textContent = old; }, 1200); }
  }
  $('btn-copy').addEventListener('click', (e) => copyLog(e.currentTarget));

  // ------------------------------------------------------------------
  // Window chrome + taskbar
  // ------------------------------------------------------------------
  const WINDOW_ORDER = ['win-game', 'win-brain', 'win-cands', 'win-ahead', 'win-log']; // taskbar order
  const windows = WINDOW_ORDER.map((id) => $(id));
  const taskButtons = new Map();
  for (const win of windows) {
    const [minB, maxB, closeB] = win.querySelectorAll('.title-bar-controls button');
    minB.addEventListener('click', () => { win.classList.toggle('minimized'); win.classList.remove('maximized'); syncChrome(); });
    maxB.addEventListener('click', () => toggleMax(win));
    closeB.addEventListener('click', () => { win.classList.add('closed'); win.classList.remove('maximized'); syncChrome(); });
    win.querySelector('.title-bar').addEventListener('dblclick', () => toggleMax(win));
    const tb = h('button', { type: 'button', title: win.dataset.title, onclick: () => {
      if (win.classList.contains('closed') || win.classList.contains('minimized')) {
        win.classList.remove('closed', 'minimized');
      } else if (!win.classList.contains('maximized')) {
        win.scrollIntoView({ behavior: 'smooth', block: 'start' });
      }
      syncChrome();
    } }, win.dataset.title);
    taskButtons.set(win, tb);
    $('task-buttons').append(tb);
  }
  function toggleMax(win) {
    const on = !win.classList.contains('maximized');
    windows.forEach((w) => w.classList.remove('maximized'));
    if (on) win.classList.remove('minimized', 'closed');
    win.classList.toggle('maximized', on);
    document.body.style.overflow = on ? 'hidden' : '';
    syncChrome();
  }
  function syncChrome() {
    for (const win of windows) {
      const maxB = win.querySelectorAll('.title-bar-controls button')[1];
      maxB.setAttribute('aria-label', win.classList.contains('maximized') ? 'Restore' : 'Maximize');
      const off = win.classList.contains('closed') || win.classList.contains('minimized');
      taskButtons.get(win).classList.toggle('off', off);
      taskButtons.get(win).classList.toggle('active', win.classList.contains('maximized'));
    }
    if (!windows.some((w) => w.classList.contains('maximized'))) document.body.style.overflow = '';
    requestAnimationFrame(layoutMap);
  }

  // Desktop icons: a click selects, and a double-click, Enter or a tap opens.
  let iconPointer = 'mouse';
  for (const icon of document.querySelectorAll('.desktop-icon')) {
    icon.addEventListener('pointerdown', (e) => { iconPointer = e.pointerType; });
    icon.addEventListener('click', (e) => {
      // detail is 0 for a click from the keyboard; touch taps follow the link as usual
      if (e.detail === 0 || iconPointer !== 'mouse') return;
      e.preventDefault();
      icon.focus(); // Safari doesn't focus links on click
    });
    icon.addEventListener('dblclick', () => window.open(icon.href, '_blank', 'noopener'));
  }

  const startMenu = $('start-menu');
  $('start-button').addEventListener('click', (e) => { e.stopPropagation(); startMenu.hidden = !startMenu.hidden; });
  document.addEventListener('click', (e) => { if (!startMenu.contains(e.target)) startMenu.hidden = true; });
  startMenu.addEventListener('click', (e) => {
    const a = e.target.closest('button')?.dataset.action;
    startMenu.hidden = true;
    if (a === 'new') newGame();
    if (a === 'copy') copyLog(null);
    if (a === 'about') $('about').hidden = false;
  });
  document.querySelectorAll('[data-close-about]').forEach((b) => b.addEventListener('click', () => { $('about').hidden = true; }));
  $('about').addEventListener('click', (e) => { if (e.target.id === 'about') $('about').hidden = true; });

  const clock = $('clock');
  const tickClock = () => { clock.textContent = new Date().toLocaleTimeString([], { hour: 'numeric', minute: '2-digit' }); };
  tickClock(); setInterval(tickClock, 15000);

  document.addEventListener('keydown', (e) => {
    if (e.key === 'Escape') {
      $('about').hidden = true; startMenu.hidden = true;
      const m = windows.find((w) => w.classList.contains('maximized'));
      if (m) toggleMax(m);
      return;
    }
    const inText = e.target.matches('input[type=text]');
    if ((e.metaKey || e.ctrlKey) && e.key.toLowerCase() === 'z' && !(inText && e.target.value)) {
      e.preventDefault();
      goTo(cursor + (e.shiftKey ? 1 : -1));
    } else if ((e.metaKey || e.ctrlKey) && e.key.toLowerCase() === 'y' && !(inText && e.target.value)) {
      e.preventDefault();
      goTo(cursor + 1);
    }
  });

  // ------------------------------------------------------------------
  // Render
  // ------------------------------------------------------------------
  function render(animate = true) {
    const s = cur();
    if (paintQ >= 0 && !(s.phase === 'question' && s.shortlist.some((q) => q.qi === paintQ))) paintQ = -1;
    renderGame(s);
    renderCands(s);
    renderAhead(s);
    renderLog();
    renderTrack(s);
    legend(paintQ >= 0 || (paintBox.checked && s.phase === 'question') ? 'split' : 'normal');
    setMapState(s, animate);
    saveHash();
  }

  // Share links carry ?r=<id>-<questions> for the og:image; it's not needed once loaded.
  const search = new URLSearchParams(location.search);
  if (search.has('r')) {
    search.delete('r');
    const q = search.toString();
    history.replaceState(null, '', location.pathname + (q ? '?' + q : '') + location.hash);
  }
  window.addEventListener('hashchange', () => { loadHash(); render(false); });
  loadHash();
  layoutMap();
  render(false);
  if (window.matchMedia('(pointer: fine)').matches) answerInput.focus();
})();
