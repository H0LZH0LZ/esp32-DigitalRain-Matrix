/* Demo: beantwortet die Anfragen der Einstellungsseite im Browser (statt FormulaRain/web.cpp) */
(function () {
  var real = window.fetch, t0 = Date.now(), nets = ['FRITZ!Box Demo'], appass = 0, paused = 0, p = null, scanAt = 0;
  var found = [['FRITZ!Box Demo', -52, 0], ['Werkstatt', -64, 0], ['Labor E-Technik', -71, 0], ['Gast', -83, 1]];
  function config() { return { p: p, paused: paused }; }
  // Grenzen und Standardwerte kommen aus derselben Tabelle wie in der Firmware (settings.h)
  function ready() { return view.ready.then(function () { if (!p) { p = view.params(); } }); }
  function answer(path, d) {
    if (path === '/api/config') {
      for (var k in p) { if (d.has(k)) { p[k][0] = Math.min(p[k][2], Math.max(p[k][1], +d.get(k))); } }
      if (d.has('paused')) { paused = +d.get('paused'); }
      return config();
    }
    if (path === '/api/defaults') { for (var q in p) { p[q][0] = p[q][3]; } return config(); }
    if (path === '/api/status') {
      var on = nets.length > 0;
      return { online: +on, ssid: nets[0] || '', ip: on ? '192.168.178.42' : '', rssi: on ? -52 : 0, ap: +!on, appass: appass,
               fps: 50, heap: 118, up: Math.round((Date.now() - t0) / 1000) + 5400, v: 'Demo', nets: nets };
    }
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
    if (path === '/api/appass') { appass = d.get('pw') ? 1 : 0; return { r: 'ok' }; }
  }
  window.fetch = function (url, opt) {
    if (String(url).indexOf('/api/') !== 0) { return real.apply(this, arguments); }
    return ready().then(function () {
      return new Response(JSON.stringify(answer(url, (opt && opt.body) || new URLSearchParams())), { headers: { 'Content-Type': 'application/json' } });
    });
  };
})();
