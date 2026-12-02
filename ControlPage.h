#pragma once
#include <pgmspace.h>
const char CONTROL_PAGE[] PROGMEM = R"KRATPAGE(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#101619">
<title>KRAT · Car control</title>
<style>
:root{color-scheme:dark;--bg:#101619;--card:#192226;--line:#2e3b40;--muted:#a5b7be;--text:#f4f7f8;--accent:#c8f17a;--red:#ff8b86}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:15px/1.5 system-ui,-apple-system,Segoe UI,sans-serif}main{max-width:1000px;margin:auto;padding:28px 22px 40px}header{display:flex;justify-content:space-between;align-items:center;gap:16px;margin-bottom:34px}.brand{font-size:22px;letter-spacing:.14em;font-weight:850}.tag,.eyebrow{color:var(--muted);font-size:11px;text-transform:uppercase;letter-spacing:.14em}.pill{border:1px solid var(--line);border-radius:30px;padding:7px 13px;color:var(--muted);font-size:12px}.intro{margin-bottom:22px}h1{font-size:clamp(29px,5vw,43px);line-height:1.12;letter-spacing:-.04em;margin:8px 0 12px}p{color:var(--muted);margin:8px 0}.layout{display:grid;grid-template-columns:1.1fr 1fr;gap:18px}.card{background:var(--card);border:1px solid var(--line);border-radius:22px;padding:22px}.cardtop{display:flex;align-items:start;justify-content:space-between;gap:10px}h2{font-size:17px;margin:0 0 5px}h3{font-size:15px;margin:16px 0 8px}.hint{font-size:12px;color:var(--muted)}#status{color:var(--accent);font-weight:650}#status.bad{color:var(--red)}.smallbutton,select,input[type=number]{border:1px solid var(--line);background:#101a1e;color:var(--text);border-radius:10px;padding:10px 12px;font:inherit}.smallbutton{cursor:pointer;font-size:12px;font-weight:700}.smallbutton.primary{background:var(--accent);border-color:var(--accent);color:#15210b}.smallbutton:disabled{opacity:.45;cursor:default}.pad{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin:24px auto;max-width:340px}.drive{height:88px;border:1px solid #3b4e54;background:#243238;color:var(--text);border-radius:17px;font-size:33px;cursor:pointer;touch-action:none;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none}.drive span{display:block;font:10px system-ui;margin-top:0;letter-spacing:.06em;color:var(--muted)}.drive.held{background:var(--accent);color:#16210e;border-color:var(--accent);transform:scale(.97)}.drive.held span{color:#16210e}.drive:disabled{opacity:.35;cursor:default}#stop{background:#3d2729;border-color:#754446;color:#ffb1ac;font-size:15px;font-weight:850}#stop span{color:#e5a6a1}.readouts{display:grid;grid-template-columns:1fr 1fr;gap:10px}.readout{background:#111b1f;border-radius:13px;padding:12px 15px}.readout strong{font:650 24px ui-monospace,monospace;display:block}.rangehead{display:flex;align-items:center;justify-content:space-between;margin:18px 0 10px}.rangehead label{font-weight:650}.rangehead output{color:var(--accent);font:650 22px ui-monospace,monospace}input[type=range]{width:100%;accent-color:var(--accent);height:24px;margin:0;cursor:pointer}.scale{display:flex;justify-content:space-between;font-size:11px;color:var(--muted)}.mode{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:14px}.mode button{padding:11px;border:1px solid var(--line);background:#111b1f;color:var(--muted);border-radius:10px;cursor:pointer;font-weight:650}.mode button.selected{color:var(--accent);border-color:#77914b}.notice{padding:11px 13px;border-left:2px solid var(--accent);background:#111b1f;font-size:12px;color:var(--muted);border-radius:0 8px 8px 0;margin:18px 0 0}.details{margin-top:18px}details{border:1px solid var(--line);border-radius:16px;background:var(--card);margin-top:12px;padding:16px 20px}summary{font-weight:650;cursor:pointer}.formgrid{display:grid;grid-template-columns:1fr 1fr;gap:14px;margin-top:18px}.formgrid label{display:grid;gap:7px;color:var(--muted);font-size:12px}.check{display:flex!important;align-items:center;gap:8px!important}.check input{accent-color:var(--accent);width:18px;height:18px}select,input[type=number]{width:100%;min-width:0}.actions{display:flex;align-items:center;flex-wrap:wrap;gap:12px;margin-top:18px}#saveMessage{font-size:12px;color:var(--muted)}.testgrid{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin-top:15px}.testgrid .drive{height:63px;font-size:19px}.warning{color:#e5c590;font-size:13px}footer{color:#778e97;font-size:11px;text-align:center;margin-top:26px}button:focus-visible,input:focus-visible,select:focus-visible,summary:focus-visible{outline:2px solid var(--accent);outline-offset:4px}kbd{border:1px solid var(--line);border-radius:4px;padding:1px 4px;color:#d4e0e3;font-size:11px}.full{grid-column:1/-1}
@media(max-width:640px){main{padding:20px 15px 30px}header{margin-bottom:26px}.layout{grid-template-columns:1fr}.card{padding:19px}.intro p{font-size:13px}.pad{margin:20px auto}.drive{height:80px}.formgrid{gap:12px}.testgrid{grid-template-columns:1fr 1fr}.tag{font-size:10px}.pill{font-size:10px;padding:6px 9px}}
.voicecard{margin-top:18px}.voicegrid{display:grid;grid-template-columns:1.4fr 1fr;gap:22px;margin-top:15px}.voiceheard{background:#111b1f;padding:12px 14px;border-radius:12px;margin-top:12px;min-height:52px;overflow-wrap:anywhere}.voiceheard strong{color:var(--accent)}#voiceMessage{font-size:13px;color:var(--muted)}#voiceMic{font-size:12px;color:var(--accent);overflow-wrap:anywhere}.voiceprefs label{display:grid;gap:8px;color:var(--muted);font-size:12px}.voiceprefs .actions{margin-top:12px}@media(max-width:640px){.voicegrid{grid-template-columns:1fr;gap:12px}}
</style>
</head>
<body><main>
<header><div><div class="brand">KRAT<span style="color:var(--accent)">.</span></div><div class="tag">Wireless car control</div></div><div class="pill">LOCAL · 192.168.4.1</div></header>
<div class="intro"><div class="eyebrow">You’re in the driver’s seat</div><h1>A little more control.</h1><p>Hold a direction to move. Release to stop.</p></div>
<div class="layout">
<section class="card" aria-label="Movement controls">
<div class="cardtop"><div><h2>Drive</h2><div id="status" role="status" aria-live="polite">Connecting…</div></div><button id="connect" class="smallbutton">Reconnect</button></div>
<div class="pad">
<div></div><button class="drive" data-action="F" aria-label="Hold to move forward" disabled>↑<span>FORWARD</span></button><div></div>
<button class="drive" data-action="L" aria-label="Hold to turn left" disabled>←<span>LEFT</span></button>
<button id="stop" class="drive" aria-label="Stop immediately">STOP<span>SPACE</span></button>
<button class="drive" data-action="R" aria-label="Hold to turn right" disabled>→<span>RIGHT</span></button>
<div></div><button class="drive" data-action="B" aria-label="Hold to move backward" disabled>↓<span>REVERSE</span></button><div></div>
</div>
<div class="readouts"><div class="readout"><div class="eyebrow">Channel A · PWM</div><strong id="pwmA">0</strong></div><div class="readout"><div class="eyebrow">Channel B · PWM</div><strong id="pwmB">0</strong></div></div>
<p class="hint" style="margin-top:15px">Keyboard: <kbd>W A S D</kbd> or arrow keys. <kbd>Space</kbd> stops.</p>
</section>
<section class="card" aria-label="Speed and turning">
<h2>Make it feel right.</h2><p class="hint">Speed changes apply while you’re driving.</p>
<div class="rangehead"><label for="speed">Drive speed</label><output id="speedValue" for="speed">150</output></div>
<input id="speed" type="range" min="0" max="255" value="150"><div class="scale"><span>0 · STOP</span><span>255 · MAX PWM</span></div>
<h3 style="margin-top:25px">Turn style</h3><div class="mode"><button id="smooth" class="selected" aria-pressed="true">Smooth arc</button><button id="pivot" aria-pressed="false">Pivot turn</button></div>
<div class="rangehead"><label for="inner">Inside wheel speed</label><output id="innerValue" for="inner">35%</output></div>
<input id="inner" type="range" min="0" max="85" value="35"><div class="scale"><span>TIGHTER TURN</span><span>WIDER TURN</span></div>
<div class="notice" id="turnHint">Smooth arc slows the inside wheels. Pivot turns drive the two sides in opposite directions.</div>
<div class="notice">A missing command stream cuts motor power after about 0.65 seconds under normal operation. Reconnect after a link failure.</div>
</section>
</div>
<section class="card voicecard" aria-label="Offline voice control">
<div class="cardtop"><div><h2>Voice control</h2><div id="voiceMic">Windows PC microphone · offline recognition</div></div><button id="voiceToggle" class="smallbutton primary" disabled>Enable voice</button></div>
<div class="voicegrid"><div><div id="voiceMessage" role="status" aria-live="polite">Run the PC voice controller and open its address to enable voice.</div><div class="voiceheard"><span class="hint">LAST HEARD</span><br><strong id="voiceHeard">—</strong></div><p class="hint">Say “forward”, “backward”, “left”, “right” or “stop”. Manual controls have priority.</p></div>
<div class="voiceprefs"><label for="voiceDuration">Movement per voice command<select id="voiceDuration" disabled><option value="300">0.3 seconds</option><option value="700" selected>0.7 seconds</option><option value="1000">1 second</option><option value="1500">1.5 seconds</option></select></label><p class="hint">Uses your drive speed, turn style and saved wheel calibration. Each voice movement stops automatically.</p><p class="hint">Your Windows PC listens. Your Android phone can use these same controls through the PC’s address.</p></div></div>
</section>
<div class="details">
<details id="calibration"><summary>Wheel mapping &amp; straight-line adjustment</summary>
<p class="hint">Identify channel A below first, then save its side. Percentages reduce the faster side. Start with both at 100%.</p>
<div class="formgrid">
<label>Channel A drives<select id="aIsLeft"><option value="1">Left wheels (initial assumption)</option><option value="0">Right wheels</option></select></label>
<div><div class="hint">Direction correction</div><label class="check"><input id="invertA" type="checkbox">Flip channel A</label><label class="check"><input id="invertB" type="checkbox">Flip channel B</label></div>
<label>Left output limit (%)<input id="leftPercent" type="number" min="0" max="100" value="100" inputmode="numeric"></label>
<label>Right output limit (%)<input id="rightPercent" type="number" min="0" max="100" value="100" inputmode="numeric"></label>
</div><div class="actions"><button id="save" class="smallbutton primary" disabled>Save to car</button><span id="saveMessage" role="status">Mapping and limits survive a restart.</span></div>
</details>
<details id="tester"><summary>Test one motor-driver channel</summary>
<p class="warning">Lift all wheels off the ground first. Hold one test button for a brief pulse.</p><p class="hint">Tests bypass the left/right limits and use PWM 140. “+” uses the current forward polarity. Each hold ends after 0.9 seconds.</p>
<div class="testgrid"><button class="drive" data-action="A+" disabled>A +<span>TEST A</span></button><button class="drive" data-action="A-" disabled>A −<span>TEST A</span></button><button class="drive" data-action="B+" disabled>B +<span>TEST B</span></button><button class="drive" data-action="B-" disabled>B −<span>TEST B</span></button></div>
<p class="hint">A should move only one side’s two wheels; B should move the other side. If a side’s two wheels oppose each other, correct its motor wiring.</p>
</details>
</div><footer>ESP8266 · Offline after voice setup · Shared PC &amp; phone controls through the PC controller</footer>
</main>
<script>
'use strict';
const $ = id => document.getElementById(id);
let sid = 0, sequence = 0, generation = 0, pending = null, connecting = false, saving = false;
let pointer = null, action = '', testTimer = null, pivot = false, gesture = 0;
const PC_VOICE = Boolean(window.KRAT_PC_VOICE);
let voiceEnabled = false, voiceBusy = false, remoteSource = 'idle', voiceConfigTimer;
let voiceConfigQueue = Promise.resolve(), voiceConfigDirty = 0, voiceConfigScheduled = false;
const keys = new Set();
const movementButtons = [...document.querySelectorAll('[data-action]')];
function status(text, bad = false) { $('status').textContent = text; $('status').classList.toggle('bad', bad); }
function enableControls() {
  movementButtons.forEach(button => button.disabled = !sid || saving || connecting);
  $('save').disabled = !sid || saving || connecting;
  $('connect').disabled = saving || connecting;
  $('voiceToggle').disabled = !PC_VOICE || !sid || saving || connecting || voiceBusy;
  $('voiceDuration').disabled = !PC_VOICE || !sid || voiceBusy;
}
function clearInput() {
  pointer = null; action = ''; keys.clear(); clearTimeout(testTimer);
  movementButtons.forEach(button => button.classList.remove('held'));
}
function display(data) {
  if (data.a !== undefined) $('pwmA').textContent = data.a;
  if (data.b !== undefined) $('pwmB').textContent = data.b;
  if (data.voice && PC_VOICE) renderVoice(data.voice);
}
function loadConfig(config) {
  $('aIsLeft').value = config.aIsLeft ? '1' : '0';
  $('invertA').checked = config.invertA; $('invertB').checked = config.invertB;
  $('leftPercent').value = config.leftPercent; $('rightPercent').value = config.rightPercent;
}
async function request(path, values = null, options = {}) {
  const controller = options.controller || new AbortController();
  const timer = setTimeout(() => controller.abort(), options.timeout || 450);
  try {
    const response = await fetch(path, {
      method: values === null ? 'GET' : 'POST', cache: 'no-store',
      headers: values === null ? {} : {'Content-Type':'application/x-www-form-urlencoded'},
      body: values === null ? undefined : new URLSearchParams(values).toString(),
      signal: controller.signal, keepalive: !!options.keepalive
    });
    const data = await response.json();
    if (!response.ok) throw new Error(data.error || 'Request failed');
    return data;
  } finally { clearTimeout(timer); }
}
function fallbackStop(oldSid) {
  // This stop applies only to the failed session, not a later reconnect.
  request('/api/stop', oldSid ? {sid:oldSid} : {}, {keepalive:true}).catch(() => {});
}
function loseLink(message, oldSid = sid) {
  const hadSession = sid;
  sid = 0; generation++; clearInput();
  if (pending) pending.controller.abort();
  pending = null; enableControls(); status(message + ' · Reconnect', true);
  if (hadSession) fallbackStop(oldSid);
}
async function connect() {
  if (connecting || saving) return;
  const oldSid = sid;
  sid = 0; generation++; const mine = generation;
  clearInput(); if (pending) pending.controller.abort(); pending = null;
  connecting = true; enableControls(); status('Connecting…');
  if (oldSid) fallbackStop(oldSid);
  try {
    const data = await request('/api/connect', {}, {timeout:1500});
    if (mine !== generation) return;
    sid = data.sid; sequence = 0; display(data); loadConfig(data.config); status('Ready · hold to drive');
  } catch (error) {
    if (mine === generation) status('Cannot reach car · Reconnect', true);
  } finally { connecting = false; enableControls(); }
}
function desired() {
  if (!sid || saving) return {mode:'drive', x:0, y:0};
  const speed = Number($('speed').value), inner = Math.round(speed * Number($('inner').value) / 100);
  if (action && /^[AB][+-]$/.test(action)) {
    const pwm = action[1] === '+' ? 140 : -140;
    return {mode:'test', x:action[0] === 'A' ? pwm : 0, y:action[0] === 'B' ? pwm : 0};
  }
  let forward = 0, turn = 0;
  if (pointer !== null) {
    forward = action === 'F' ? 1 : action === 'B' ? -1 : 0;
    turn = action === 'L' ? -1 : action === 'R' ? 1 : 0;
  } else {
    forward = (keys.has('f') ? 1 : 0) - (keys.has('b') ? 1 : 0);
    turn = (keys.has('r') ? 1 : 0) - (keys.has('l') ? 1 : 0);
  }
  if (!turn) return {mode:'drive', x:forward * speed, y:forward * speed};
  if (!forward && pivot) return {mode:'drive', x:turn * speed, y:-turn * speed};
  const direction = forward || 1;
  return {mode:'drive', x:direction * (turn < 0 ? inner : speed), y:direction * (turn < 0 ? speed : inner)};
}
async function transmit(forceStop = false) {
  if (!sid || (saving && !forceStop)) return false;
  if (pending && !forceStop) return false;
  if (pending) pending.controller.abort();
  const mine = {controller:new AbortController(), seq:++sequence, sid, generation};
  pending = mine;
  const values = forceStop ? {mode:'drive', x:0, y:0} : desired();
  try {
    const data = await request('/api/drive', {...values, sid:mine.sid, seq:mine.seq, gesture}, {controller:mine.controller});
    if (mine.generation !== generation || mine.seq !== sequence) return false;
    display(data);
    if (data.blocked) { clearInput(); status('Input cancelled · press a new direction'); return true; }
    status(values.x || values.y ? (values.mode === 'test' ? 'Testing · release to stop' : 'Driving · release to stop') : 'Stopped · ready');
    return true;
  } catch (error) {
    // A newer STOP supersedes an aborted/in-flight movement request.
    if (mine.generation === generation && mine.seq === sequence) loseLink('Control link lost', mine.sid);
    return false;
  } finally { if (pending === mine) pending = null; }
}
async function stop() {
  clearInput();
  if (sid) return transmit(true);
  status('Requesting stop…', true);
  try {
    const data = await request('/api/stop', {}, {keepalive:true}); display(data);
    status('Stopped · Reconnect'); return true;
  } catch { status('Stop unconfirmed · check car power', true); return false; }
}
movementButtons.forEach(button => {
  button.addEventListener('contextmenu', event => event.preventDefault());
  button.addEventListener('pointerdown', event => {
    if (!sid || saving || connecting || pointer !== null || event.button !== 0 || !event.isPrimary) return;
    event.preventDefault(); keys.clear(); gesture++; pointer = event.pointerId; action = button.dataset.action;
    button.setPointerCapture(event.pointerId); button.classList.add('held'); transmit();
    if (action.length === 2) testTimer = setTimeout(() => { if (pointer !== null) stop(); }, 900);
  });
  button.addEventListener('lostpointercapture', event => { if (event.pointerId === pointer) stop(); });
});
window.addEventListener('pointerup', event => { if (event.pointerId === pointer) stop(); });
window.addEventListener('pointercancel', event => { if (event.pointerId === pointer) stop(); });
const keyMap = {ArrowUp:'f',w:'f',ArrowDown:'b',s:'b',ArrowLeft:'l',a:'l',ArrowRight:'r',d:'r'};
window.addEventListener('keydown', event => {
  if (event.code === 'Space' || event.key === 'Escape') { event.preventDefault(); if (!event.repeat) stop(); return; }
  if (event.target.closest('input,select,textarea,summary') || !sid || saving || connecting || pointer !== null || event.repeat) return;
  const value = keyMap[event.key] || keyMap[event.key.toLowerCase()];
  if (!value) return; event.preventDefault();
  if (!keys.has(value)) { if (!keys.size) gesture++; keys.add(value); transmit(); }
});
window.addEventListener('keyup', event => {
  const value = keyMap[event.key] || keyMap[event.key.toLowerCase()];
  if (!value || !keys.has(value)) return; event.preventDefault(); keys.delete(value);
  if (!keys.size) stop(); else transmit();
});
window.addEventListener('blur', () => { if (action || keys.size) stop(); });
document.addEventListener('visibilitychange', () => { if (document.hidden && sid) stop(); });
window.addEventListener('pagehide', () => { clearInput(); if (sid) fallbackStop(sid); });
$('stop').addEventListener('click', stop);
$('connect').addEventListener('click', connect);
['speed','inner'].forEach(id => $(id).addEventListener('input', () => {
  $(id + 'Value').textContent = $(id).value + (id === 'inner' ? '%' : '');
  if (action || keys.size) transmit();
  scheduleVoiceConfig();
}));
function setTurnMode(value) {
  if (action || keys.size || remoteSource === 'voice') stop();
  pivot = value;
  $('smooth').classList.toggle('selected', !pivot); $('pivot').classList.toggle('selected', pivot);
  $('smooth').setAttribute('aria-pressed', String(!pivot)); $('pivot').setAttribute('aria-pressed', String(pivot));
  $('inner').disabled = pivot;
  scheduleVoiceConfig();
}
$('smooth').addEventListener('click', () => setTurnMode(false));
$('pivot').addEventListener('click', () => setTurnMode(true));
['calibration','tester'].forEach(id => $(id).addEventListener('toggle', () => { if (sid) stop(); }));
$('save').addEventListener('click', async () => {
  if (!sid || saving) return;
  const left = Number($('leftPercent').value), right = Number($('rightPercent').value);
  if ($('leftPercent').value === '' || $('rightPercent').value === '' || !Number.isInteger(left) || !Number.isInteger(right) || left < 0 || left > 100 || right < 0 || right > 100) {
    $('saveMessage').textContent = 'Use whole percentages from 0 to 100.'; return;
  }
  saving = true; enableControls(); $('saveMessage').textContent = 'Saving…';
  try {
    if (!await stop() || !sid) throw new Error('Reconnect, then save again.');
    const data = await request('/api/settings', {
      sid, seq:++sequence, aIsLeft:$('aIsLeft').value,
      invertA:$('invertA').checked ? 1 : 0, invertB:$('invertB').checked ? 1 : 0,
      leftPercent:left, rightPercent:right
    }, {timeout:1500});
    loadConfig(data.config); display(data); $('saveMessage').textContent = 'Saved to car.';
  } catch (error) { $('saveMessage').textContent = error.message; }
  finally { saving = false; enableControls(); }
});
function renderVoice(voice) {
  const previousSource = remoteSource;
  voiceEnabled = Boolean(voice.enabled); remoteSource = voice.source;
  $('voiceToggle').textContent = voiceEnabled ? 'Disable voice' : 'Enable voice';
  $('voiceMic').textContent = voice.mic || 'Windows PC microphone';
  $('voiceMessage').textContent = voice.message || '';
  $('voiceHeard').textContent = voice.heard || '—';
  // Keep the two pages in step without overwriting a slider being edited.
  if (!voiceConfigDirty && !voiceConfigScheduled && !action && !keys.size && voice.preferences) {
    const p = voice.preferences;
    for (const id of ['speed', 'inner']) {
      if (document.activeElement !== $(id)) {
        $(id).value = p[id]; $(id + 'Value').textContent = p[id] + (id === 'inner' ? '%' : '');
      }
    }
    if (document.activeElement !== $('voiceDuration')) $('voiceDuration').value = String(p.duration);
    pivot = Boolean(p.pivot);
    $('smooth').classList.toggle('selected', !pivot); $('pivot').classList.toggle('selected', pivot);
    $('smooth').setAttribute('aria-pressed', String(!pivot)); $('pivot').setAttribute('aria-pressed', String(pivot));
    $('inner').disabled = pivot;
  }
  if (!action && !keys.size && !pending && sid && !connecting) {
    if (remoteSource === 'voice') status('Voice move · automatic stop');
    else if (previousSource === 'voice') status('Stopped · ready');
  }
}
function sendVoiceConfig() {
  if (!PC_VOICE || !sid) return Promise.resolve();
  voiceConfigDirty++;
  const mine = generation;
  const values = {sid, speed:$('speed').value, inner:$('inner').value,
    pivot:pivot ? 1 : 0, duration:$('voiceDuration').value};
  const work = voiceConfigQueue.catch(() => {}).then(() => {
    if (mine !== generation) return;
    return request('/voice/config', values, {timeout:1000});
  });
  voiceConfigQueue = work.finally(() => { voiceConfigDirty--; });
  return voiceConfigQueue;
}
function scheduleVoiceConfig() {
  if (!PC_VOICE) return;
  clearTimeout(voiceConfigTimer);
  voiceConfigScheduled = true;
  voiceConfigTimer = setTimeout(() => {
    const work = sendVoiceConfig(); voiceConfigScheduled = false;
    work.catch(error => { $('voiceMessage').textContent = error.message; });
  }, 120);
}
$('voiceDuration').addEventListener('change', scheduleVoiceConfig);
$('voiceToggle').addEventListener('click', async () => {
  if (!PC_VOICE || !sid || voiceBusy) return;
  const enable = !voiceEnabled;
  voiceBusy = true; enableControls();
  try {
    if (!await stop() || !sid) throw new Error('Reconnect to the car first.');
    clearTimeout(voiceConfigTimer); await sendVoiceConfig(); voiceConfigScheduled = false;
    const data = await request('/voice/toggle', {sid, enabled:enable ? 1 : 0}, {timeout:1500});
    display(data);
  } catch (error) { $('voiceMessage').textContent = error.message; }
  finally { voiceBusy = false; enableControls(); }
});
let pollingVoice = false;
if (PC_VOICE) setInterval(async () => {
  if (pollingVoice || !sid || connecting) return;
  pollingVoice = true; const mine = generation;
  try {
    const data = await request('/voice/status?sid=' + sid, null, {timeout:1000});
    if (mine !== generation) return;
    display(data);
    if (data.connected === false) loseLink('Car disconnected');
  } catch { if (mine === generation && !connecting) loseLink('PC controller unreachable'); }
  finally { pollingVoice = false; }
}, 500);
// Only one regular command is in flight. Stops supersede it with a higher sequence.
setInterval(() => { if (sid && !saving && (action || keys.size)) transmit(); }, 120);
setInterval(async () => {
  if (!sid || action || keys.size || pending || saving || connecting || document.hidden) return;
  const mine = generation;
  try { const data = await request('/api/status'); if (mine === generation) display(data); }
  catch { if (mine === generation) loseLink('Car unreachable'); }
}, 1500);
connect();
</script></body></html>)KRATPAGE";
