/*
 * sound.js - SoundIL replacement: plays the original MML files with a
 * small 4-channel wavetable/noise synthesizer modeled on the WonderSwan.
 *
 * The MML sources are embedded by the build (NAMETRY_MML, see build.ps1).
 * Instrument waveforms are approximations: SoundIL's default instrument
 * set is not part of the game sources.
 */
(function () {
  'use strict';

  var TICKS_PER_WHOLE = 384;           // 96 per quarter note
  var NOTE = { c: 0, d: 2, e: 4, f: 5, g: 7, a: 9, b: 11 };

  /* ---------------- MML compiler ---------------- */

  // Compile one track's MML text into a list of ops.
  function compileTrack(src) {
    var ops = [], i = 0;
    function num(def) {
      var m = /^\d+/.exec(src.substr(i));
      if (!m) return def;
      i += m[0].length;
      return parseInt(m[0], 10);
    }
    function dots() {
      var d = 0;
      while (src[i] === '.') { d++; i++; }
      return d;
    }
    while (i < src.length) {
      var ch = src[i++];
      var lc = ch.toLowerCase();
      if (ch === ';') { while (i < src.length && src[i] !== '\n') i++; continue; }
      if (/\s/.test(ch)) continue;
      if (NOTE.hasOwnProperty(lc) || lc === 'r') {
        var pc = lc === 'r' ? null : NOTE[lc];
        while (src[i] === '+' || src[i] === '#' || src[i] === '-') {
          if (pc !== null) pc += src[i] === '-' ? -1 : 1;
          i++;
        }
        var len = num(0);
        ops.push({ op: 'N', pc: pc, len: len, dots: dots() });
        continue;
      }
      switch (lc) {
        case 't': ops.push({ op: 'T', v: num(120) }); break;
        case 'o': ops.push({ op: 'O', v: num(4) }); break;
        case 'q': ops.push({ op: 'Q', v: num(8) }); break;
        case 'v': ops.push({ op: 'V', v: num(15) }); break;
        case 'l': ops.push({ op: 'L', v: num(4), dots: dots() }); break;
        case '<': ops.push({ op: '<' }); break;
        case '>': ops.push({ op: '>' }); break;
        case '@':
          if (src[i] === 'B' || src[i] === 'b') { i++; num(0); }   // @B: ignored
          else ops.push({ op: '@', v: num(0) });
          break;
        case '[': ops.push({ op: '[', v: num(2) }); break;
        case ']': ops.push({ op: ']' }); if (src[i] === '!') i++; break;
        default: break; // unknown command: skip
      }
    }
    return ops;
  }

  // Split a song file into tracks: "#n ... #m ... /"
  function compileSong(text) {
    text = text.replace(/;[^\n]*/g, '');
    var end = text.indexOf('/');
    if (end >= 0) text = text.substr(0, end);
    var tracks = [], re = /#(\d+)/g, m, marks = [];
    while ((m = re.exec(text))) marks.push({ ch: +m[1], at: m.index, body: m.index + m[0].length });
    marks.forEach(function (mk, k) {
      var stop = k + 1 < marks.length ? marks[k + 1].at : text.length;
      tracks.push({ ch: mk.ch, ops: compileTrack(text.substring(mk.body, stop)) });
    });
    return tracks;
  }

  // Sound effects are separated by "##"
  function compileSE(text) {
    text = text.replace(/;[^\n]*/g, '');
    var end = text.indexOf('/');
    if (end >= 0) text = text.substr(0, end);
    return text.split('##').map(compileSong).filter(function (t) { return t.length; });
  }

  /* ---------------- sequencer ---------------- */

  function lenTicks(n, d) {
    var t = TICKS_PER_WHOLE / n, add = t;
    for (var k = 0; k < d; k++) { add /= 2; t += add; }
    return Math.round(t);
  }

  function Track(ch, ops) {
    this.ch = ch; this.ops = ops; this.pc = 0; this.stack = [];
    this.oct = 4; this.q = 8; this.vol = 15; this.inst = 0; this.len = lenTicks(4, 0);
    this.wait = 0; this.gate = 0; this.freq = 0; this.on = false; this.done = ops.length === 0;
  }

  // Advance one tick. `seq` receives tempo changes.
  Track.prototype.tick = function (seq) {
    if (this.done) return;
    if (this.wait > 0) {
      this.wait--;
      if (this.gate > 0 && --this.gate === 0) this.on = false;
      if (this.wait > 0) return;
    }
    var guard = 0;
    while (this.wait === 0 && !this.done && guard++ < 10000) {
      if (this.pc >= this.ops.length) { this.done = true; this.on = false; break; }
      var o = this.ops[this.pc++];
      switch (o.op) {
        case 'T': seq.tempo = o.v; break;
        case 'O': this.oct = o.v; break;
        case 'Q': this.q = o.v; break;
        case 'V': this.vol = o.v; break;
        case '@': this.inst = o.v; break;
        case 'L': this.len = lenTicks(o.v, o.dots); break;
        case '<': this.oct--; break;
        case '>': this.oct++; break;
        case '[': this.stack.push({ start: this.pc, count: o.v }); break;
        case ']':
          var top = this.stack[this.stack.length - 1];
          if (top) {
            if (--top.count > 0) this.pc = top.start;
            else this.stack.pop();
          }
          break;
        case 'N':
          var t = o.len ? lenTicks(o.len, o.dots) : this.len;
          if (!o.len && o.dots) { var add = t; for (var k = 0; k < o.dots; k++) { add /= 2; t += add; } t = Math.round(t); }
          this.wait = t;
          if (o.pc === null) { this.on = false; this.gate = 0; }
          else {
            var midi = (this.oct + 1) * 12 + o.pc;
            this.midi = midi;
            this.freq = 440 * Math.pow(2, (midi - 69) / 12);
            this.on = true;
            this.gate = Math.max(1, Math.round(t * this.q / 8));
            this.trigger = true;
          }
          break;
      }
    }
  };

  function Sequencer(tracks) {
    this.tempo = 120;
    this.tracks = tracks.map(function (t) { return new Track(t.ch, t.ops); });
    this.acc = 0;
  }
  Sequencer.prototype.done = function () {
    return this.tracks.every(function (t) { return t.done; });
  };
  Sequencer.prototype.advance = function (sec) {
    // ticks per second = tempo (quarters/min) * 96 / 60
    this.acc += sec * this.tempo * 96 / 60;
    while (this.acc >= 1) {
      this.acc -= 1;
      for (var i = 0; i < this.tracks.length; i++) this.tracks[i].tick(this);
    }
  };
  // Length of a song in seconds (used for se_check / bgm_check)
  function songSeconds(tracks) {
    var s = new Sequencer(tracks), sec = 0, step = 1 / 600;
    s.tracks.forEach(function (t) { t.tick(s); });
    while (!s.done() && sec < 600) { s.advance(step); sec += step; }
    return sec;
  }

  /* ---------------- WonderSwan sound hardware ----------------
   * Modeled on the documented hardware (ws.nesdev.org "Sound"):
   *  - 4 channels, each a 32-step wavetable of 4-bit samples
   *  - the wave index advances every (2048 - divisor) cycles of 3.072 MHz,
   *    with an 11-bit divisor, so pitches are quantized like the real thing
   *  - per-channel 4-bit volume; channel output = sample * volume
   *  - channel 4 noise: 15-bit LFSR, new bit = NOT(bit7 XOR tap bit),
   *    stepped at the same rate as the wave index
   *  - mixed unclamped, output at 24000 Hz; the internal speaker takes the
   *    11-bit mono sum shifted down to 8 bits (100% setting)
   * The music driver runs once per frame (75.47 Hz), so note changes land
   * on frame boundaries.  This timing is an assumption: SoundIL is
   * undocumented.
   */

  var HW_RATE = 24000;
  var CPU_CLOCK = 3072000;
  var DRIVER_HZ = 3072000 / (256 * 159);       // 75.47 Hz frame rate
  var NOISE_TAP = 14;                          // tap mode 0 (32767-step sequence)

  function wave(fn) {
    var w = new Uint8Array(32);
    for (var i = 0; i < 32; i++) w[i] = Math.max(0, Math.min(15, Math.round(fn(i))));
    return w;
  }
  // Instrument waveforms: approximations (SoundIL's own set is not available)
  var WAVES = {
    0: wave(function (i) { return i < 16 ? 15 : 0; }),                       // square
    1: wave(function (i) { return i < 16 ? 15 : 0; }),                       // square
    2: wave(function (i) { return i < 16 ? i : 31 - i; }),                   // triangle
    3: wave(function (i) { return i < 8 ? 15 : 0; }),                        // pulse 25%
    8: wave(function (i) { return 15 - i / 2; }),                            // saw
    9: wave(function (i) { return i < 4 ? 15 : (i < 16 ? 9 : 0); })          // bright pulse
  };

  // Frequency in Hz -> 11-bit divisor (one wave period = 32 index steps)
  function divisorFor(freq) {
    var d = Math.round(2048 - CPU_CLOCK / (32 * freq));
    return Math.max(0, Math.min(2047, d));
  }

  function HwChannel() {
    this.vol = 0; this.div = 0; this.wave = WAVES[0]; this.noise = false;
    this.idx = 0; this.acc = 0; this.lfsr = 0; this.out = 0;
  }
  // Latch the registers from a sequencer track (once per driver frame)
  HwChannel.prototype.latch = function (track, noise, fade) {
    if (!track || !track.on) { this.vol = 0; return; }
    this.vol = Math.round(track.vol * fade);
    this.div = divisorFor(track.freq);
    this.noise = noise;
    this.wave = WAVES[track.inst] || WAVES[0];
  };
  HwChannel.prototype.sample = function () {
    if (!this.vol) return 0;
    this.acc += CPU_CLOCK / (2048 - this.div) / HW_RATE;
    var steps = this.acc | 0;
    this.acc -= steps;
    if (this.noise) {
      for (var k = 0; k < steps; k++) {
        var bit = (~((this.lfsr >> 7) ^ (this.lfsr >> NOISE_TAP))) & 1;
        this.lfsr = ((this.lfsr << 1) | bit) & 0x7fff;
        this.out = bit ? 15 : 0;
      }
    } else {
      this.idx = (this.idx + steps) & 31;   // the index is never reset
      this.out = this.wave[this.idx];
    }
    return this.out * this.vol;
  };

  /* ---------------- SoundIL facade ---------------- */

  var MML = window.NAMETRY_MML || {};
  var songs = [MML.gov_bgm, MML.game_bgm, MML.rank_bgm].map(function (t) { return t ? compileSong(t) : []; });
  var ses = MML.ntr_se ? compileSE(MML.ntr_se) : [];
  var seLen = ses.map(songSeconds);
  var songLen = songs.map(songSeconds);

  var ctx = null, node = null;
  var bgm = null, bgmLoop = false, bgmId = -1, bgmEnd = 0, bgmFade = 1, bgmFading = false;
  var se = null, seEnd = 0;
  var hw = [new HwChannel(), new HwChannel(), new HwChannel(), new HwChannel()];
  var frameAcc = 0, hwAcc = 1, hold = 0, dcIn = 0, dcOut = 0;

  function now() { return performance.now() / 1000; }

  function ensureContext() {
    if (ctx) return;
    var AC = window.AudioContext || window.webkitAudioContext;
    if (!AC) return;
    ctx = new AC();
    node = ctx.createScriptProcessor(1024, 0, 1);
    node.onaudioprocess = process;
    node.connect(ctx.destination);
  }

  // One run of the music driver: advance the songs, then write the registers.
  function driverFrame() {
    var dt = 1 / DRIVER_HZ;
    if (bgm && bgmFading) { bgmFade -= dt / 1.5; if (bgmFade <= 0) { bgm = null; bgmFading = false; } }
    if (bgm) {
      bgm.advance(dt);
      if (bgm.done()) bgm = bgmLoop ? startSeq(songs[bgmId]) : null;
    }
    if (se) { se.advance(dt); if (se.done()) se = null; }

    var src = [null, null, null, null], fade = [1, 1, 1, 1];
    if (bgm) bgm.tracks.forEach(function (t) { src[t.ch & 3] = t; fade[t.ch & 3] = Math.max(0, bgmFade); });
    if (se) se.tracks.forEach(function (t) { src[t.ch & 3] = t; fade[t.ch & 3] = 1; });   // SE takes over its channel
    for (var c = 0; c < 4; c++) hw[c].latch(src[c], c === 3, fade[c]);
  }

  // One 24 kHz output sample through the internal speaker path
  function hwSample() {
    if ((frameAcc += DRIVER_HZ / HW_RATE) >= 1) { frameAcc -= 1; driverFrame(); }
    var sum = hw[0].sample() + hw[1].sample() + hw[2].sample() + hw[3].sample();
    var spk = (sum >> 3) & 0xff;                       // 11-bit sum -> 8-bit speaker
    dcOut = spk - dcIn + 0.995 * dcOut;               // coupling capacitor (DC removal)
    dcIn = spk;
    return dcOut / 128;
  }

  function process(ev) {
    var out = ev.outputBuffer.getChannelData(0), n = out.length, step = HW_RATE / ctx.sampleRate;
    for (var i = 0; i < n; i++) {
      hwAcc += step;
      while (hwAcc >= 1) { hwAcc -= 1; hold = hwSample(); }   // hold each 24 kHz sample
      out[i] = hold;
    }
  }

  function startSeq(tracks) {
    var s = new Sequencer(tracks);
    s.tracks.forEach(function (t) { t.tick(s); });  // fetch first notes
    return s;
  }

  var sound = {
    unlock: function () {
      ensureContext();
      if (ctx && ctx.state === 'suspended') ctx.resume();
    },
    bgmPlay: function (id, loop) {
      ensureContext();
      if (!songs[id]) return;
      bgmId = id; bgmLoop = !!loop; bgmFade = 1; bgmFading = false;
      bgm = startSeq(songs[id]);
      bgmEnd = now() + songLen[id];
    },
    bgmStop: function () { bgm = null; bgmEnd = 0; },
    bgmFadeout: function () { bgmFading = true; bgmEnd = now() + 1.5; },
    bgmCheck: function () { return (bgmLoop && bgm) || now() < bgmEnd ? 1 : 0; },
    sePlay: function (n) {
      ensureContext();
      if (!ses[n]) return;
      se = startSeq(ses[n]);
      seEnd = now() + seLen[n];
    },
    seStop: function () { se = null; seEnd = 0; },
    seCheck: function () { return now() < seEnd ? 1 : 0; }
  };

  window.NametrySound = sound;
})();
