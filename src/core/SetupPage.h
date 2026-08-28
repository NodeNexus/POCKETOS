// SetupPage.h: the page a phone gets from the setup hotspot. Kept in flash.
#pragma once
#include <Arduino.h>

const char SETUP_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Set up PocketOS</title>
<style>
:root{--bg:#f3f5f8;--card:#fff;--ink:#14181f;--dim:#596273;--line:#cfd6e0;--accent:#0060c8;--on:#fff;--bad:#b3261e}
@media(prefers-color-scheme:dark){:root{--bg:#0d1117;--card:#161b22;--ink:#e2e6ee;--dim:#98a3b5;--line:#313b4b;--accent:#4cc6e0;--on:#06141a;--bad:#ff8f85}}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,sans-serif}
main{max-width:460px;margin:auto;padding:20px 16px 40px}
h1{font-size:1.5rem;margin:0 0 4px}
p{margin:0 0 16px;color:var(--dim)}
form{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:16px;display:grid;gap:16px}
label{display:grid;gap:6px;font-weight:600}
small{font-weight:400;color:var(--dim)}
input,select,button{font:inherit;min-height:46px;width:100%;border-radius:8px}
input,select{color:inherit;background:var(--bg);border:1px solid var(--line);padding:10px}
button{background:var(--accent);color:var(--on);border:0;font-weight:650;cursor:pointer}
button:disabled{opacity:.5}
:focus-visible{outline:3px solid var(--accent);outline-offset:2px}
.show{display:flex;gap:8px;align-items:center;font-weight:400}
.show input{width:20px;min-height:20px;height:20px;margin:0}
.bad{color:var(--bad)}
[hidden]{display:none!important}
</style>
</head>
<body>
<main>
<h1>Set up PocketOS</h1>
<p id="intro">Everything you type here is stored on the device only.</p>
<form id="form">
<label>Wi-Fi network
<select id="list"><option value="">Looking for networks…</option></select></label>
<label id="other" hidden>Name of the network
<input id="name" maxlength="32" autocomplete="off" autocapitalize="none" spellcheck="false"></label>
<label>Password
<input id="password" type="password" maxlength="63" autocomplete="off">
<span class="show"><input type="checkbox" id="show"> Show the password</span></label>
<label>City
<input id="place" maxlength="60" placeholder="London">
<small>For the weather and the clock. Leave it empty to go without.</small></label>
<label>Raspberry Pi to watch
<input id="monitor" maxlength="60" placeholder="192.168.1.50:5000" autocapitalize="none" spellcheck="false">
<small>Only if you run pi_status.py on a Pi.</small></label>
<p id="problem" class="bad" role="alert" hidden></p>
<button id="save">Save</button>
</form>
</main>
<script>
const $ = id => document.getElementById(id);
let saved = '', known = false;
function fill(networks) {
  const best = new Map();
  for (const n of networks) if (!best.has(n.name) || best.get(n.name).signal < n.signal) best.set(n.name, n);
  const names = [...best.values()].sort((a, b) => b.signal - a.signal);
  $('list').replaceChildren(...names.map(n => new Option(n.name + (n.open ? ' (no password)' : ''), n.name)), new Option('Another network…', '*'));
  known = best.has(saved);
  $('list').value = known ? saved : saved || !names.length ? '*' : names[0].name;
  if (saved && !known) $('name').value = saved;
  pick();
}
function pick() {
  $('other').hidden = $('list').value !== '*';
  $('password').placeholder = saved && chosen() === saved ? 'Unchanged' : '';
}
const chosen = () => $('list').value === '*' ? $('name').value : $('list').value;
async function load(first) {
  try {
    const s = await (await fetch('/api/state')).json();
    if (first) { saved = s.ssid; $('place').value = s.place; $('monitor').value = s.monitor; }
    if (s.scanning) return setTimeout(load, 1500, false);
    fill(s.networks);
  } catch { setTimeout(load, 2000, first); }
}
$('list').onchange = $('name').oninput = pick;
$('show').onchange = () => $('password').type = $('show').checked ? 'text' : 'password';
$('form').onsubmit = async event => {
  event.preventDefault();
  $('save').disabled = true;
  $('problem').hidden = true;
  const body = new URLSearchParams({ ssid: chosen(), password: $('password').value, place: $('place').value, monitor: $('monitor').value });
  try {
    const answer = await fetch('/api/save', { method: 'POST', body });
    if (!answer.ok) throw new Error(await answer.text());
    $('form').hidden = true;
    $('intro').textContent = 'Saved. PocketOS connects to your Wi-Fi now. You can close this page.';
  } catch (error) {
    $('problem').textContent = error instanceof TypeError ? 'The device did not answer. Is your phone still on its Wi-Fi?' : error.message;
    $('problem').hidden = false;
    $('save').disabled = false;
  }
};
load(true);
</script>
</body>
</html>
)HTML";
