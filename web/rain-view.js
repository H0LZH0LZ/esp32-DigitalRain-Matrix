/* Laufende Anzeige im Browser: rain.cpp aus der Firmware als WebAssembly (RAIN_WASM).
   Benutzt von Projektseite, Einstellungsseite des Geräts und Demo.
     const v = new RainView(canvas); await v.ready; v.set('speed', 50); v.paused = true;   */
/* Schreibweise aus formulas.h als HTML */
window.formulaHtml = function (s) {
  return s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
    .replace(/_\{([^}]*)\}/g, '<sub>$1</sub>').replace(/_(.)/g, '<sub>$1</sub>').replace(/\^(.)/g, '<sup>$1</sup>');
};
window.RainView = function (cv) {
  var self = this, ctx = cv.getContext('2d'), img = document.createElement('canvas'), ictx = img.getContext('2d');
  var ex = null, W = 320, H = 170, rot = 1, fresh = {}, clock = 0, idx = {};   // eigene Uhr, damit man vorspulen kann
  function draw() {
    var t = self.clock();
    ex.time(t[0], t[1], t[2]);
    var p = ex.frame(clock);
    if (img.width !== W || img.height !== H) { img.width = W; img.height = H; }
    ictx.putImageData(new ImageData(new Uint8ClampedArray(ex.memory.buffer, p, W * H * 4), W, H), 0, 0);
    // Wie am Board: Das Gerät liegt quer mit USB rechts (rotation 1) und bleibt stehen, das Bild dreht sich
    var cw = 320, ch = 170;
    if (cv.width !== cw || cv.height !== ch) { cv.width = cw; cv.height = ch; }
    ctx.setTransform(1, 0, 0, 1, cw / 2, ch / 2);
    ctx.rotate((rot - 1) * Math.PI / 2);
    ctx.imageSmoothingEnabled = false;
    ctx.drawImage(img, -W / 2, -H / 2);
  }
  function skip(ms) {   // vorspulen, damit nach dem Laden und Drehen schon etwas zu sehen ist
    ex.pause(0);
    for (var t = 0; t < ms; t += 100) { clock += 100; ex.frame(clock); }
    ex.pause(self.paused ? 1 : 0);
    draw();
  }
  // Uhrzeit in der eingestellten Zeitzone, ohne Einstellung die des Browsers: [Stunde, Minute, Sekunde]
  var zoneId = null, clockAt = 0, clockNow = null;
  self.clock = function () {
    var s = Math.floor(Date.now() / 1000), d = new Date();
    if (s === clockAt && clockNow) { return clockNow; }
    clockAt = s; clockNow = [d.getHours(), d.getMinutes(), d.getSeconds()];
    if (zoneId) {
      try {
        clockNow = new Intl.DateTimeFormat('en-GB', { timeZone: zoneId, hour: '2-digit', minute: '2-digit', second: '2-digit', hourCycle: 'h23' })
          .format(d).split(':').map(Number);
      } catch (e) {}
    }
    return clockNow;
  };
  self.zones = function () {   // [{i, id, de, en, january, july}]
    var out = [];
    for (var i = 0; i < ex.zones(); i++) {
      out.push({ i: i, id: self.str(ex.zone(i, 0)), de: self.str(ex.zone(i, 1)), en: self.str(ex.zone(i, 2)), january: ex.zoneOffset(i, 0), july: ex.zoneOffset(i, 1) });
    }
    return out;
  };
  self.paused = false;
  self.pause = function (p) { self.paused = !!p; if (ex) { ex.pause(p ? 1 : 0); } };
  self.str = function (ptr) {
    var u = new Uint8Array(ex.memory.buffer), e = ptr;
    while (u[e]) { e++; }
    return new TextDecoder().decode(u.slice(ptr, e));
  };
  self.set = function (key, value) {
    if (!ex || !(key in idx)) { return; }
    ex.set(idx[key], value);
    if (key in fresh && +value !== fresh[key]) { fresh[key] = +value; skip(10000); return; }   // fängt sonst leer an
    if (key === 'zone') { zoneId = self.str(ex.zone(+value, 0)); clockNow = null; }
    if (key === 'rotation' && value !== rot) {
      rot = value; W = rot % 2 ? 320 : 170; H = rot % 2 ? 170 : 320;
      ex.resize(W, H); skip(10000);
    } else { draw(); }
  };
  self.params = function () {   // {Schlüssel: [Wert, kleinster, größter, Standard]} wie /api/config
    var o = {};
    for (var k in idx) { var d = ex.limit(idx[k], 2); o[k] = [d, ex.limit(idx[k], 0), ex.limit(idx[k], 1), d]; }
    return o;
  };
  self.formula = function (i, what) { return self.str(ex.text(i, what)); };   // what 0 Formel, 1 deutsch, 2 englisch, 3 Formel englisch
  self.moment = function () { if (ex) { ex.moment(); } };
  self.presets = function () {   // je Voreinstellung {Schlüssel: Wert}, Reihenfolge wie Mode in profiles.h
    var keys = Object.keys(idx), out = [];
    for (var m = 0; m < 5; m++) {
      var o = {};
      for (var k = 0; k < ex.looks(); k++) { o[keys[ex.look(k)]] = ex.preset(m, k); }
      out.push(o);
    }
    return out;
  };
  self.ready = Promise.resolve().then(function () {
    var bytes = Uint8Array.from(atob(window.RAIN_WASM), function (c) { return c.charCodeAt(0); });
    return WebAssembly.instantiate(bytes, {});
  }).then(function (r) {
    self.ex = ex = r.instance.exports;
    if (ex._initialize) { ex._initialize(); }
    for (var i = 0; i < ex.params(); i++) { idx[self.str(ex.key(i))] = i; }
    ex.begin(W, H, (Math.random() * 4294967295) >>> 0);
    ['fall', 'upward', 'lang', 'original'].forEach(function (k) { fresh[k] = ex.limit(idx[k], 2); });
    skip(10000);
    var last = performance.now(), visible = true;
    if (window.IntersectionObserver) {
      new IntersectionObserver(function (e) { visible = e[e.length - 1].isIntersecting; }).observe(cv);
    }
    requestAnimationFrame(function loop(now) {
      clock += Math.min(100, now - last); last = now;
      if (visible) { draw(); }
      requestAnimationFrame(loop);
    });
    return self;
  });
};
