// ChronoVault website behaviour. All rules are checked by the C++ backend;
// this file only sends requests and shows the results.
const $ = (id) => document.getElementById(id);
const PAGES = ['dashboard', 'missions', 'explorers', 'history', 'stats'];
let dashboard = {missions:0, energy:500, maxEnergy:500, explorers:4, completed:0, recent:[]};
let allMissions = [];

const escapeHtml = (s) => String(s).replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));

function toast(message, kind = 'ok') {
  const el = document.createElement('div');
  el.className = `toast ${kind}`;
  el.textContent = message;
  $('toasts').appendChild(el);
  setTimeout(() => el.remove(), 4000);
}

function go(page) {
  document.querySelectorAll('.page').forEach(p => p.hidden = true);
  $('page-' + page).hidden = false;
  document.querySelectorAll('[data-page]').forEach(a => a.classList.toggle('active', a.dataset.page === page));
  $('sidebar').classList.remove('open');
  if (page === 'dashboard') loadDashboard();
  if (page === 'history') loadMissions();
  if (page === 'missions') loadPending();
  if (page === 'explorers') loadExplorers();
  if (page === 'stats') loadStats();
  window.location.hash = page;
}
document.querySelectorAll('[data-page]').forEach(a => a.addEventListener('click', e => { e.preventDefault(); go(a.dataset.page); }));
document.querySelectorAll('[data-goto]').forEach(b => b.addEventListener('click', () => go(b.dataset.goto)));
$('menuBtn').addEventListener('click', () => $('sidebar').classList.toggle('open'));

async function api(url, options = {}) {
  const r = await fetch(url, {headers:{'Content-Type':'application/json'}, ...options});
  let data = {};
  try { data = await r.json(); } catch {}
  if (!r.ok) throw new Error(data.error || 'The request could not be completed.');
  return data;
}

// ---------- small HTML builders ----------
function missionCard(m) {
  return `<div class="row between" style="padding:12px 0;border-bottom:1px solid var(--line);gap:12px"><div><b>${escapeHtml(m.name)}</b><div class="hint">${escapeHtml(m.timeline)} · ${escapeHtml(m.explorerType)}</div><div class="hint">${escapeHtml(m.result)}</div></div><div style="text-align:right"><span class="badge b-${escapeHtml(m.status)}">${escapeHtml(m.status)}</span><div class="hint">${m.energy} CU</div>${m.status === 'Planned' ? `<button class="btn sm" style="margin-top:6px" onclick="launchMission(${m.id})">Launch</button>` : ''}</div></div>`;
}

function actionButtons(m) {
  if (m.status !== 'Planned') return `<button class="btn ghost sm" onclick="duplicateMission(${m.id})">Duplicate</button>`;
  return `<div class="actions"><button class="btn sm" onclick="launchMission(${m.id})">Launch</button><button class="btn ghost sm" onclick="openEdit(${m.id})">Edit</button><button class="btn ghost sm" onclick="duplicateMission(${m.id})">Duplicate</button><button class="btn danger sm" onclick="cancelMission(${m.id})">Cancel</button></div>`;
}

function rowHtml(m) {
  return `<tr><td>#${m.id}</td><td><b>${escapeHtml(m.name)}</b><div class="hint">${escapeHtml(m.result)}</div></td><td>${escapeHtml(m.timeline)}</td><td>${escapeHtml(m.explorerType)}</td><td>${m.energy} CU</td><td><span class="badge b-${escapeHtml(m.status)}">${escapeHtml(m.status)}</span></td><td>${actionButtons(m)}</td></tr>`;
}

function meterRows(obj, total) {
  const keys = Object.keys(obj);
  if (!keys.length) return '<div class="empty">No data yet.</div>';
  return keys.map(k => `<div class="meter"><span>${escapeHtml(k)}</span><div class="bar"><span style="width:${total ? obj[k] * 100 / total : 0}%"></span></div><span class="muted">${obj[k]}</span></div>`).join('');
}

// ---------- loading data ----------
async function loadDashboard() {
  try {
    dashboard = await api('/api/dashboard');
    $('statMissions').textContent = dashboard.missions;
    $('statEnergy').textContent = dashboard.energy;
    $('statExplorers').textContent = dashboard.explorers;
    $('statCompleted').textContent = dashboard.completed;
    $('energyHint').textContent = dashboard.energy + ' CU';
    $('explorerPill').textContent = dashboard.explorers + ' registered';
    $('energyText').textContent = `${dashboard.energy} / ${dashboard.maxEnergy} CU`;
    $('energyBar').style.width = (dashboard.energy * 100 / dashboard.maxEnergy) + '%';
    $('energyPill').textContent = dashboard.energy < 100 ? 'Low' : 'Operational';
    $('energyPill').className = 'pill ' + (dashboard.energy < 100 ? 'bad' : 'ok');
    $('recentList').innerHTML = dashboard.recent.length ? dashboard.recent.map(missionCard).join('') : '<div class="empty">No missions yet. Create your first mission to get started.</div>';
    await loadPending();
  } catch (e) { toast(e.message, 'bad'); }
}

async function loadPending() {
  try {
    const pending = await api('/api/missions?status=Planned');
    $('pendingList').innerHTML = pending.length ? pending.map(missionCard).join('') : '<div class="empty">No pending missions.</div>';
  } catch (e) { toast(e.message, 'bad'); }
}

async function loadMissions() {
  const q = new URLSearchParams({search: $('searchBox').value.trim(), status: $('statusFilter').value, explorer: $('explorerFilter').value});
  try {
    const ms = await api('/api/missions?' + q.toString());
    allMissions = ms;
    $('historyRows').innerHTML = ms.length ? ms.map(rowHtml).join('') : '<tr><td colspan="7" class="muted">No missions match your search.</td></tr>';
    $('resultCount').textContent = `Showing ${ms.length} mission${ms.length === 1 ? '' : 's'}`;
    await loadPending();
  } catch (e) { toast(e.message, 'bad'); }
}

async function loadExplorers() {
  try {
    const es = await api('/api/explorers');
    const icons = {Historian:'⌛', Engineer:'⚙', Guardian:'⬡', Scientist:'✦'};
    $('explorerCards').innerHTML = es.map(e => `<article class="card exp ${e.type}"><div class="row"><div class="glyph" style="font-size:1.4rem">${icons[e.type] || '◈'}</div><div><h2 style="margin:0">${escapeHtml(e.name)}</h2><span class="type">${escapeHtml(e.type)}</span></div></div><p class="muted">${escapeHtml(e.action)}</p><p class="hint">${escapeHtml(e.ability)}</p><div class="row between"><span class="pill ${e.available ? 'ok' : 'bad'}">${e.available ? 'Available for assignment' : 'On leave'}</span><button class="btn ghost sm" onclick="setAvailability('${e.type}', ${!e.available})">${e.available ? 'Put on leave' : 'Make available'}</button></div></article>`).join('');
  } catch (e) { $('explorerCards').innerHTML = `<div class="banner">${escapeHtml(e.message)}</div>`; }
}

async function loadStats() {
  try {
    const s = await api('/api/stats');
    $('sTotal').textContent = s.total;
    $('sRate').textContent = s.completionRate;
    $('sAvg').textContent = s.averageEnergy;
    $('sSession').textContent = s.createdThisSession;
    $('byStatus').innerHTML = meterRows(s.byStatus, s.total);
    $('byExplorer').innerHTML = meterRows(s.byExplorer, s.total);
    $('byTimeline').innerHTML = meterRows(s.byTimeline, s.total);
    $('energyReport').textContent = s.energyReport;
    $('largest').textContent = s.largestMission ? `Largest mission: ${s.largestMission.name} (${s.largestMission.energy} CU).` : 'No missions yet.';
  } catch (e) { toast(e.message, 'bad'); }
}

async function refreshAll() { await loadDashboard(); if (!$('page-history').hidden) await loadMissions(); if (!$('page-explorers').hidden) await loadExplorers(); if (!$('page-stats').hidden) await loadStats(); }

// ---------- create mission ----------
$('missionForm').addEventListener('submit', async e => {
  e.preventDefault();
  const payload = {name: $('missionName').value.trim(), timeline: $('timeline').value, explorerType: $('explorerType').value};
  if ($('energy').value !== '') payload.energy = Number($('energy').value);   // no energy -> backend default (overload)
  try {
    const m = await api('/api/missions', {method:'POST', body:JSON.stringify(payload)});
    $('missionName').value = '';
    $('missionFeedback').textContent = `Mission #${m.id} created. ${m.energy} CU reserved.`;
    toast('Mission created successfully.');
    await loadDashboard();
  } catch (err) { $('missionFeedback').textContent = err.message; toast(err.message, 'bad'); }
});

// ---------- mission actions ----------
async function launchMission(id) {
  try { const m = await api(`/api/missions/${id}/launch`, {method:'POST', body:'{}'}); toast(`Mission launched: ${m.result}`); await refreshAll(); }
  catch (e) { toast(e.message, 'bad'); }
}
async function cancelMission(id) {
  if (!confirm(`Cancel mission #${id} and return its energy to the reserve?`)) return;
  try { await api(`/api/missions/${id}/cancel`, {method:'POST', body:'{}'}); toast('Mission cancelled. Energy returned.'); await refreshAll(); }
  catch (e) { toast(e.message, 'bad'); }
}
async function duplicateMission(id) {
  try { const m = await api(`/api/missions/${id}/duplicate`, {method:'POST', body:'{}'}); toast(`Copy created as mission #${m.id}.`); await refreshAll(); }
  catch (e) { toast(e.message, 'bad'); }
}
async function setAvailability(type, available) {
  try { await api(`/api/explorers/${type}/availability`, {method:'POST', body:JSON.stringify({available})}); toast(`${type} is now ${available ? 'available' : 'on leave'}.`); await refreshAll(); }
  catch (e) { toast(e.message, 'bad'); }
}

// ---------- edit dialog ----------
let editingId = null;
function openEdit(id) {
  const m = allMissions.find(x => x.id === id) || dashboard.recent.find(x => x.id === id);
  if (!m) return;
  editingId = id;
  $('editId').textContent = '#' + id;
  $('editName').value = m.name; $('editTimeline').value = m.timeline; $('editExplorer').value = m.explorerType; $('editEnergy').value = m.energy;
  $('editFeedback').textContent = '';
  $('editDialog').showModal();
}
$('editClose').addEventListener('click', () => $('editDialog').close());
$('editCancel').addEventListener('click', () => $('editDialog').close());
$('editForm').addEventListener('submit', async e => {
  e.preventDefault();
  const payload = {name: $('editName').value.trim(), timeline: $('editTimeline').value, explorerType: $('editExplorer').value, energy: Number($('editEnergy').value)};
  try { await api(`/api/missions/${editingId}`, {method:'PUT', body:JSON.stringify(payload)}); $('editDialog').close(); toast('Mission updated.'); await refreshAll(); }
  catch (err) { $('editFeedback').textContent = err.message; toast(err.message, 'bad'); }
});

// ---------- search and filter ----------
let searchTimer = null;
$('searchBox').addEventListener('input', () => { clearTimeout(searchTimer); searchTimer = setTimeout(loadMissions, 200); });
$('statusFilter').addEventListener('change', loadMissions);
$('explorerFilter').addEventListener('change', loadMissions);
$('clearFilters').addEventListener('click', () => { $('searchBox').value = ''; $('statusFilter').value = ''; $('explorerFilter').value = ''; loadMissions(); });

// ---------- energy and storage ----------
$('rechargeBtn').addEventListener('click', async () => {
  try { const r = await api('/api/energy/recharge', {method:'POST', body:JSON.stringify({amount:100})}); toast(`Recharged +${r.added} CU.`); await loadDashboard(); } catch (e) { toast(e.message, 'bad'); }
});
$('refillBtn').addEventListener('click', async () => {
  try { const r = await api('/api/energy/recharge', {method:'POST', body:'{}'}); toast(`Reserve refilled (+${r.added} CU).`); await loadDashboard(); } catch (e) { toast(e.message, 'bad'); }
});
$('saveBtn').addEventListener('click', async () => {
  try { const r = await api('/api/save', {method:'POST', body:'{}'}); toast(`Saved ${r.saved} mission(s) to ${r.file}.`); } catch (e) { toast(e.message, 'bad'); }
});
$('loadBtn').addEventListener('click', async () => {
  try { const r = await api('/api/load', {method:'POST', body:'{}'}); toast(`Loaded ${r.loaded} mission(s) from ${r.file}.`); await refreshAll(); } catch (e) { toast(e.message, 'bad'); }
});

// expose handlers used by inline onclick attributes
Object.assign(window, {launchMission, cancelMission, duplicateMission, setAvailability, openEdit});

window.addEventListener('hashchange', () => { const page = location.hash.slice(1); if (PAGES.includes(page)) go(page); });
loadDashboard();
if (PAGES.includes(location.hash.slice(1))) go(location.hash.slice(1));
