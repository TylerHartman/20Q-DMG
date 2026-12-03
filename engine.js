// 20Q engine: a pure, replayable port of the reverse-engineered scoring and
// question-selection logic (see docs/20q-extraction-and-algorithm.md).
// Every state is immutable; step(state, event) returns a new state, which is
// what makes time travel cheap and deterministic.
(function () {
  'use strict';

  // Answer response table extracted from the executable (vaddr ~0x2045a0).
  const RESPONSES = {
    U: { side: 1, bonus: 0, penalty: 0 },
    N: { side: 0, bonus: 4, penalty: 4 },
    Y: { side: 1, bonus: 4, penalty: 4 },
    D: { side: 0, bonus: 3, penalty: 1 },
    P: { side: 1, bonus: 3, penalty: 1 },
    I: { side: 0, bonus: 1, penalty: 0 },
    B: { side: 1, bonus: 1, penalty: 0 },
    K: { side: 0, bonus: 2, penalty: 0 },
    S: { side: 1, bonus: 2, penalty: 0 },
    T: { side: 1, bonus: 2, penalty: 0 },
    R: { side: 0, bonus: 4, penalty: 2 },
    W: { side: 1, bonus: 4, penalty: 2 },
  };

  const MAX_TURNS = 20;   // first guess happens after this many answers
  const HARD_LIMIT = 30;  // a wrong guess at/after this many answers ends the game
  const ACTIVE_LIMIT = 20;
  const SHORTLIST = 6;

  function createEngine(D) {
    const bytes = Uint8Array.from(atob(D.matrix), (c) => c.charCodeAt(0));
    const QN = D.questionCount;
    const RAW = D.rawQuestionCount;
    const OFF = D.rawQuestionOffset;
    const TN = D.targetCount;

    // Pre-decode the packed 4-bit matrix into 2-bit flags, [target][question].
    // bit 1 = yes side, bit 2 = strong/certain.
    const F = new Uint8Array(TN * QN);
    for (let t = 0; t < TN; t++) {
      for (let q = 0; q < QN; q++) {
        const idx = t * RAW + q + OFF;
        const b = bytes[D.matrixOffset + (idx >> 1)] || 0;
        const v = (idx & 1) === 0 ? b & 15 : b >> 4;
        F[t * QN + q] = ((v & 8) ? 1 : 0) | (((v & 7) >= 3) ? 2 : 0);
      }
    }
    const flags = (t, q) => F[t * QN + q];

    function score(answers, rejected) {
      const bonus = new Int32Array(TN);
      const penalty = new Int32Array(TN);
      for (const a of answers) {
        const rec = RESPONSES[a.code];
        for (let t = 0; t < TN; t++) {
          const f = F[t * QN + a.qi];
          const mult = (f & 2) ? 2 : 1;
          if (((f ^ rec.side) & 1) !== 0) penalty[t] += rec.penalty * mult;
          else bonus[t] += rec.bonus * mult;
        }
      }
      const total = new Int32Array(TN);
      for (let t = 0; t < TN; t++) total[t] = bonus[t] - penalty[t];

      // Active shortlist, mirroring the native active-target maintenance.
      let active;
      if (answers.length === 0) {
        active = Array.from({ length: TN }, (_, ti) => ({ ti, weight: 1 }));
      } else {
        const cand = [];
        for (let t = 0; t < TN; t++) {
          if (!rejected.has(t) && bonus[t] >= penalty[t]) cand.push({ ti: t, weight: total[t] });
        }
        cand.sort((a, b) => (b.weight - a.weight) || (a.ti - b.ti));
        active = cand.slice(0, ACTIVE_LIMIT);
        if (active.length) {
          const top = active[0].weight;
          const drop = Math.trunc(top / 3);
          let keep = top - drop - 32;
          if (answers.length === 19) keep -= 16;
          if (keep < 0) keep = 0;
          active = active.map((x) => ({ ti: x.ti, weight: x.weight - drop })).filter((x) => x.weight > keep);
        }
        if (!active.length) {
          const all = [];
          for (let t = 0; t < TN; t++) if (!rejected.has(t)) all.push({ ti: t, weight: total[t] });
          all.sort((a, b) => (b.weight - a.weight) || (a.ti - b.ti));
          active = all.slice(0, ACTIVE_LIMIT);
        }
      }

      // Full ranking of every non-rejected target, for visualization.
      const ranking = [];
      for (let t = 0; t < TN; t++) if (!rejected.has(t)) ranking.push(t);
      ranking.sort((a, b) => (total[b] - total[a]) || (a - b));
      const rank = new Int32Array(TN).fill(-1);
      ranking.forEach((t, i) => { rank[t] = i; });

      let inPlay = 0;
      const alive = new Uint8Array(TN);
      for (let t = 0; t < TN; t++) {
        if (!rejected.has(t) && (answers.length === 0 || bonus[t] >= penalty[t])) { alive[t] = 1; inPlay++; }
      }
      return { bonus, penalty, total, active, ranking, rank, alive, inPlay };
    }

    // Native balanced-split question picker (~0xe474), without the PRNG noise.
    function chooseQuestion(active, answered) {
      const pool = active.length ? active : Array.from({ length: TN }, (_, ti) => ({ ti, weight: 1 }));
      const scored = [];
      for (let q = 0; q < QN; q++) {
        if (answered.has(q)) continue;
        let yes = 0, no = 0;
        for (const tgt of pool) {
          const f = F[tgt.ti * QN + q];
          const w = tgt.weight * ((f & 2) ? 3 : 1);
          if (f & 1) yes += w; else no += w;
        }
        scored.push({ qi: q, yes, no, score: 2 * Math.min(yes, no) - Math.max(yes, no) });
      }
      // Stable: ties go to the lower question index, like a strict '>' scan.
      scored.sort((a, b) => (b.score - a.score) || (a.qi - b.qi));
      return scored.slice(0, SHORTLIST);
    }

    function finalize(s) {
      if (s.phase === 'question') {
        s.shortlist = chooseQuestion(s.active, s.answered);
        s.question = s.shortlist.length ? s.shortlist[0].qi : 0;
        s.guess = -1;
      } else if (s.phase === 'guess') {
        s.shortlist = [];
        s.question = -1;
        s.guess = s.active.length ? s.active[0].ti : s.ranking[0];
      } else {
        s.shortlist = [];
        s.question = -1;
      }
      return s;
    }

    function initial() {
      const answers = [];
      const rejected = new Set();
      return finalize({
        events: [], answers, answered: new Set(), rejected, turn: 0, phase: 'question',
        ...score(answers, rejected),
      });
    }

    // event: { type: 'answer', code } | { type: 'guess', result: 'right'|'wrong'|'close' }
    function step(s, ev) {
      if (ev.type === 'answer') {
        if (s.phase !== 'question' || !RESPONSES[ev.code]) return null;
        const e = { type: 'answer', code: ev.code, qi: s.question };
        const answers = [...s.answers, { qi: s.question, code: ev.code }];
        const answered = new Set(s.answered).add(s.question);
        const turn = s.turn + 1;
        return finalize({
          events: [...s.events, e], answers, answered, rejected: s.rejected, turn,
          phase: turn >= MAX_TURNS ? 'guess' : 'question',
          ...score(answers, s.rejected),
        });
      }
      if (ev.type === 'guess') {
        if (s.phase !== 'guess') return null;
        const e = { type: 'guess', result: ev.result, ti: s.guess };
        if (ev.result === 'right') {
          return finalize({ ...s, events: [...s.events, e], phase: 'won', guess: s.guess });
        }
        if (ev.result !== 'wrong' && ev.result !== 'close') return null;
        const rejected = ev.result === 'wrong' ? new Set(s.rejected).add(s.guess) : s.rejected;
        const over = s.turn >= HARD_LIMIT;
        return finalize({
          events: [...s.events, e], answers: s.answers, answered: s.answered, rejected, turn: s.turn,
          phase: over ? 'stumped' : 'question', guess: s.guess,
          ...score(s.answers, rejected),
        });
      }
      return null;
    }

    return { step, initial, flags, RESPONSES, MAX_TURNS, HARD_LIMIT, TN, QN };
  }

  window.Q20Engine = { createEngine };
})();
