'use strict';
const el = id => document.getElementById(id);
const names = {en:'English', hi:'Hindi · हिन्दी', kn:'Kannada · ಕನ್ನಡ', ta:'Tamil · தமிழ்', te:'Telugu · తెలుగు'};
for (const [code, name] of Object.entries(names)) el('lang').add(new Option(name, code));
let current = null, screen = 'live', darkPhone = Glove.night(), cursor;
for (const [key, fallback] of Object.entries({lang:'en',theme:'system',rate:'1',gender:'m'})) {
  el(key).value = localStorage.getItem(key) || fallback;
  el(key).onchange = () => {
    localStorage.setItem(key, el(key).value);
    if (key === 'theme') applyTheme();
    if ((key === 'lang' || key === 'gender') && current) renderPhrase(current);
  };
}
el('auto').checked = localStorage.getItem('auto') !== 'false';
el('auto').onchange = () => localStorage.setItem('auto', el('auto').checked);
function applyTheme() {
  const theme = el('theme').value;
  const dark = theme === 'dark' || (theme === 'system' && darkPhone);
  document.body.classList.toggle('dark', dark);
  Glove.chrome(dark);
}
window.onAppearance = dark => {darkPhone = dark; applyTheme();};
window.onConnection = status => {
  el('status').textContent = status;
  el('status').classList.toggle('connected', status === 'Connected');
};
window.onVoiceMessage = message => {el('notice').textContent = message;};
function translated(word) {
  const code = el('lang').value;
  if (code === 'en') return {text:word,code};
  let text = phrases[word] && phrases[word][code];
  if (typeof text === 'object') text = text[el('gender').value];
  return text ? {text,code} : {text:word,code:'en'};
}
function renderPhrase(word) {
  const item = translated(word);
  el('output').textContent = item.text;
  el('output').lang = item.code;
  el('original').textContent = item.code !== el('lang').value ? 'English fallback · Translation unavailable' :
    (item.code === 'en' ? 'English' : word);
  el('replay').disabled = false;
  return item;
}
function speak(text, code) { Glove.speak(text, code, Number(el('rate').value)); }
window.onPhrase = word => {
  current = word;
  const item = renderPhrase(word);
  const saved = Glove.save(word, item.code, item.text);
  if (el('auto').checked) speak(item.text, item.code);
  if (saved < 0) el('notice').textContent = 'History could not be saved. Check available phone storage.';
  if (screen === 'history') loadHistory(true);
};
el('replay').onclick = () => {const item = translated(current); speak(item.text, item.code);};
el('test').onclick = () => {const item = translated('HELLO'); speak(item.text,item.code);};
el('wifi').onclick = () => Glove.wifi();
function loadHistory(reset) {
  const entries = el('entries');
  if (reset) {entries.textContent = ''; cursor = Number.MAX_SAFE_INTEGER;}
  const rows = JSON.parse(Glove.history(cursor));
  if (!rows.length && reset) entries.textContent = 'Your first received phrase will appear here.';
  el('older').hidden = rows.length <= 40;
  for (const [id, time, word, lang, text] of rows.slice(0,40)) {
    cursor = id;
    const b = document.createElement('button');
    b.className = 'entry';
    for (const [tag, value] of [['strong',text],['span',word],['small',names[lang]+' · '+new Date(time).toLocaleString()]]) {
      const line = document.createElement(tag); line.textContent = value;
      if (tag === 'strong') line.lang = lang;
      b.appendChild(line);
    }
    b.onclick = () => speak(text,lang); entries.appendChild(b);
  }
}
el('older').onclick = () => loadHistory(false);
for (const button of document.querySelectorAll('nav button')) button.onclick = () => {
  screen = button.dataset.screen;
  for (const id of ['live','history','settings']) el(id).hidden = id !== screen;
  for (const b of document.querySelectorAll('nav button')) b.removeAttribute('aria-current');
  button.setAttribute('aria-current','page');
  if (screen === 'history') loadHistory(true);
  window.scrollTo(0,0);
};
applyTheme();
