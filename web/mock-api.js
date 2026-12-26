/* Demo: beantwortet die Anfragen der Einstellungsseite im Browser (statt FormulaRain/web.cpp) */
(function () {
  var real = window.fetch, t0 = Date.now(), nets = ['FRITZ!Box Demo'], appass = 0, host = 'formelregen', log = ['+0 s  Formelregen gestartet (Demo)', '+1 s  Verbinde mit "FRITZ!Box Demo"', '+3 s  Verbunden: http://formelregen-1.local oder http://192.168.178.42'], paused = 0, p = null, presets = null, mode = 0, scanAt = 0;
  var found = [['FRITZ!Box Demo', -52, 0], ['Werkstatt', -64, 0], ['Labor E-Technik', -71, 0], ['Gast', -83, 1]];
  // Voreinstellungen wie FormulaRain/profiles.h; presets[0] sind die eigenen Einstellungen
  function modified() { for (var k in presets[mode]) { if (p[k][0] !== presets[mode][k]) { return 1; } } return 0; }
  function config() { return { p: p, paused: paused, mode: mode, mod: modified() }; }
  function load(m) { mode = m; for (var k in presets[m]) { p[k][0] = presets[m][k]; } }
  // Grenzen und Standardwerte kommen aus derselben Tabelle wie in der Firmware (settings.h)
  function ready() { return view.ready.then(function () { if (!p) { p = view.params(); presets = view.presets(); p.lang[0] = lang === 'en' ? 1 : 0; p.zone[0] = Math.max(0, browserZone()); } }); }
  function answer(path, d) {
    if (path === '/api/config') {
      for (var k in p) { if (d.has(k)) { p[k][0] = Math.min(p[k][2], Math.max(p[k][1], +d.get(k))); if (mode === 0 && k in presets[0]) { presets[0][k] = p[k][0]; } } }
      if (d.has('paused')) { paused = +d.get('paused'); }
      return config();
    }
    if (path === '/api/defaults') { mode = 1; for (var q in p) { if (q !== 'lang' && q !== 'zone') { p[q][0] = p[q][3]; } } return config(); }
    if (path === '/api/backup') {
      var b = { app: 'formelregen', v: 'Demo', mode: mode, p: {}, mine: Object.assign({}, presets[0]) };
      for (var x in p) { b.p[x] = p[x][0]; }
      return b;
    }
    if (path === '/api/restore') {
      if (!d.has('mode')) { return { r: 'badfile' }; }
      mode = Math.min(4, Math.max(0, +d.get('mode')));
      for (var y in p) {
        if (d.has(y)) { p[y][0] = Math.min(p[y][2], Math.max(p[y][1], +d.get(y))); }
        if (y in presets[0] && d.has('m_' + y)) { presets[0][y] = Math.min(p[y][2], Math.max(p[y][1], +d.get('m_' + y))); }
      }
      return config();
    }
    if (path === '/api/preset') { load(+d.get('mode')); return config(); }
    if (path === '/api/mine') { mode = 0; for (var l in presets[0]) { presets[0][l] = p[l][0]; } return config(); }
    if (path.indexOf('/api/recent') === 0) {   // aus der Vorschau, hier gibt es kein anderes Display
      var ex = view.ex, seq = ex.recentSeq(), n = Math.min(ex.recentCount(), Math.max(0, seq - path.split('=')[1])), f = [];
      for (var i = 0; i < n; i++) { f.push([ex.recentFormula(i), Math.floor(ex.recentAge(i) / 1000)]); }
      return { seq: seq, f: f };
    }
    if (path === '/api/moment' || path === '/api/time') { return { r: 'ok' }; }
    if (path === '/api/status') {
      var on = nets.length > 0;
      return { base: host, host: host + '-1', boards: [], online: +on, ssid: nets[0] || '', ip: on ? '192.168.178.42' : '', rssi: on ? -52 : 0, ap: +!on, appass: appass,
               fps: 50, heap: 118, up: Math.round((Date.now() - t0) / 1000) + 5400, v: 'Demo', time: view.clock().slice(0, 2).map(function (n) { return String(n).padStart(2, '0'); }).join(':'), nets: nets };
    }
    if (path === '/api/log') { return log.join('\n') + '\n'; }
    if (path === '/api/restart' || path === '/api/reset') { setTimeout(function () { location.reload(); }, 1200); return { r: 'ok' }; }
    if (path === '/api/scan') { scanAt = Date.now(); return { running: 1 }; }
    if (path === '/api/scan?poll') {
      return Date.now() - scanAt < 1500 ? { running: 1 } : { running: 0, networks: found.map(function (f) { return { ssid: f[0], rssi: f[1], open: f[2] }; }) };
    }
    if (path === '/api/wifi') {
      var s = d.get('ssid');
      if (nets.indexOf(s) < 0) { if (nets.length >= 8) { return { r: 'full' }; } nets.push(s); }
      return { r: 'ok' };
    }
    if (path === '/api/wifi/delete') { nets = nets.filter(function (n) { return n !== d.get('ssid'); }); return { r: 'ok' }; }
    if (path === '/api/host') { if (!/^[a-z0-9]([a-z0-9-]{0,30}[a-z0-9])?$/i.test(d.get('name'))) { return { r: 'badname' }; } host = d.get('name').toLowerCase(); return { r: 'ok' }; }
    if (path === '/api/appass') { appass = d.get('pw') ? 1 : 0; return { r: 'ok' }; }
  }
  window.fetch = function (url, opt) {
    if (String(url).indexOf('/api/') !== 0) { return real.apply(this, arguments); }
    return ready().then(function () {
      var a = answer(url, (opt && opt.body) || new URLSearchParams());
      return new Response(typeof a === 'string' ? a : JSON.stringify(a), { headers: { 'Content-Type': 'application/json' } });
    });
  };
})();
