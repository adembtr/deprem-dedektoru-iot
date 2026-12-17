// Headless Chrome (CDP) ile Deprem sayfasina simulasyon verisi verip ekran goruntusu alir
import { spawn } from 'node:child_process';
const out = process.argv[2];
const ch = spawn('google-chrome', ['--headless=new', '--disable-gpu', '--hide-scrollbars', '--remote-debugging-port=9333',
  '--user-data-dir=' + process.env.PROF, 'about:blank'], { stdio: 'ignore' });
const bekle = ms => new Promise(r => setTimeout(r, ms));
let ws;
for (let i = 0; i < 40; i++) { try { const l = await (await fetch('http://127.0.0.1:9333/json/list')).json(); const p = l.find(t => t.type === 'page'); if (p) { ws = p.webSocketDebuggerUrl; break; } } catch {} await bekle(250); }
const sok = new WebSocket(ws); await new Promise(r => sok.onopen = r);
let id = 0; const bekleyen = new Map();
sok.onmessage = e => { const m = JSON.parse(e.data); if (m.id && bekleyen.has(m.id)) { bekleyen.get(m.id)(m); bekleyen.delete(m.id); } };
const cdp = (method, params = {}) => new Promise(r => { const i = ++id; bekleyen.set(i, r); sok.send(JSON.stringify({ id: i, method, params })); });
await cdp('Page.enable');
await cdp('Emulation.setDeviceMetricsOverride', { width: 1400, height: 1000, deviceScaleFactor: 1.5, mobile: false });
await cdp('Page.navigate', { url: 'http://deprem.localhost:8765/?usb=1' });
await bekle(2500);
const besle = `(() => {
  USB.acik = true; usbGoster();
  const bid = 4242, J = o => usbSatir('#J ' + JSON.stringify(o)), Y = o => usbSatir('#Y ' + JSON.stringify(o));
  const yavas = { tc: 24.6, px: 0.8, py: -1.1, eg: 0.3, egik: 0, r: 0.02, f: 0, who: 104, ut: 612000, heap: 29700, ap: 0, stb: 0, sta: '', sip: '-', tg: 0, tgb: '', ip: '192.168.4.1', ses: 7, d: 10, sl: 45, n: 1, bid };
  J(Object.assign({}, yavas, { olaylar: [{ no: 1, k: 7, b: 1200, s: 0, p: 0, t: 0, w: 0, z: 0, f: 0, sim: 0 }] }));
  let i = 0, tit = 0.002, t0 = 600000; const N = 220, BAS = 15, SON = 165;
  const zam = setInterval(() => {
    for (let k = 0; k < 5; k++) {                       // 100 Hz ic hesap, 20 Hz satir
      const n = i * 5 + k, t = n / 100, sh = i >= BAS && i < SON;
      const a = sh ? 1.2 * Math.min(1, (i - BAS) / 75) : 0;
      var x = a * Math.sin(2 * Math.PI * 3 * t) + (Math.random() - .5) * .004;
      var y = 0.5 * a * Math.sin(2 * Math.PI * 2 * t + 1) + (Math.random() - .5) * .004;
      var z = 1 + (Math.random() - .5) * .004;
      tit = tit * 0.85 + Math.hypot(x, y, z - 1) * 0.15;
    }
    usbSatir('titresim:' + tit.toFixed(4) + ',esik:0.0200,alarm:' + (i >= BAS + 4 && i < SON + 10 ? 1 : 0) + ',x:' + x.toFixed(3) + ',y:' + y.toFixed(3) + ',z:' + z.toFixed(3));
    const ut = t0 + i * 50;
    if (i === BAS + 4) usbSatir('#O ' + JSON.stringify({ no: 2, k: 5, b: t0 + BAS * 50, s: 0, p: 0.214, t: 0.06, w: 0, z: 0, f: 0, sim: 1 }));
    if (i === SON + 10) usbSatir('#O ' + JSON.stringify({ no: 3, k: 0, b: t0 + SON * 50, s: (SON - BAS) * 50, p: 1.296, t: 0.842, w: 14, z: 2, f: 3.0, sim: 1 }));
    if (i % 4 === 0) {
      const al = i >= BAS + 4 && i < SON + 10, uy = i >= SON + 10;
      Y({ e: 0.02, a: al ? 1 : 0, m: 0, sv: al ? 3 : 0, k: 0, st: al ? 1 : (uy ? 2 : 0), u: uy ? 1 : 0, uk: uy ? Math.max(1, 10 - Math.floor((i - SON - 10) / 20)) : -1,
          ad: al ? (i - BAS) * 50 : 0, sc: al ? 1 : 0, sim: i < SON ? 1 : 0, n: i >= SON + 10 ? 3 : (i >= BAS + 4 ? 2 : 1), bid, t: 0.842, p: 1.296, w: 14, wp: 0.6, dz: 2 });
    }
    if (i % 20 === 0) J(Object.assign({}, yavas, { ut, f: i > BAS && i < SON ? 3.0 : 0, n: i >= SON + 10 ? 3 : (i >= BAS + 4 ? 2 : 1) }));
    if (++i >= N) clearInterval(zam);
  }, 50);
  return 'ok';
})()`;
console.log((await cdp('Runtime.evaluate', { expression: besle, returnByValue: true })).result?.result?.value);
await bekle(12500);
const m = await cdp('Page.getLayoutMetrics');
const h = Math.ceil(m.result.cssContentSize.height);
await cdp('Emulation.setDeviceMetricsOverride', { width: 1400, height: h, deviceScaleFactor: 1.5, mobile: false });
await bekle(800);
const g = await cdp('Page.captureScreenshot', { format: 'png' });
(await import('node:fs')).writeFileSync(out, Buffer.from(g.result.data, 'base64'));
console.log('yukseklik', h);
sok.close(); ch.kill();
