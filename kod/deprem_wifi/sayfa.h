// Web arayuzu: durum panosu, canli grafikler, olay gunlugu, ayarlar
// (NodeMCU WiFi ile ve Proje/grafik_usb.py ile ayni sayfa; dis kaynak kullanmaz)
#pragma once
const char SAYFA[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="tr"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Deprem Dedektörü</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 48 48'%3E%3Crect width='48' height='48' rx='12' fill='%23ef4444'/%3E%3Cpath d='M5 26h8l3-9 5 20 5-26 5 22 3-7h9' fill='none' stroke='white' stroke-width='3.5' stroke-linecap='round' stroke-linejoin='round'/%3E%3C/svg%3E">
<style>
:root{--bg:#0b1120;--kart:#111a2e;--kart2:#17233b;--cizgi:#22314d;--yazi:#e2e8f0;--soluk:#8a9bb5;--mavi:#38bdf8;--kirmizi:#ef4444;--turuncu:#f59e0b;--yesil:#22c55e}
*{box-sizing:border-box}
body{margin:0;font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;color:var(--yazi);min-height:100vh;
 background:radial-gradient(900px 500px at 0% -10%,#1e3a5f55,transparent),radial-gradient(700px 400px at 100% 0%,#7f1d1d33,transparent),var(--bg)}
.sayfa{max-width:1440px;margin:0 auto;padding:18px 20px 26px}
header.ust{display:flex;justify-content:space-between;align-items:center;gap:12px;flex-wrap:wrap;margin-bottom:16px}
.marka{display:flex;align-items:center;gap:13px}
.logo{width:48px;height:48px;flex:none;filter:drop-shadow(0 6px 16px #ef444466)}
h1{font-size:23px;margin:0;letter-spacing:.2px}
.alt{color:var(--soluk);font-size:13px;margin-top:3px}
.usb-kutu{display:flex;align-items:center;gap:18px;flex-wrap:wrap;margin-bottom:16px;border:1px solid #38bdf866;background:linear-gradient(135deg,#0c4a6e55,var(--kart))}
.usb-kutu .ik{width:52px;height:52px;border-radius:14px;background:#38bdf822;color:#38bdf8;display:grid;place-items:center;flex:none}
.usb-kutu .ik svg{width:28px;height:28px;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}
.usb-kutu h2{margin:0 0 4px;font-size:18px}.usb-kutu p{margin:0;color:var(--soluk);font-size:13px;line-height:1.5}
.usb-kutu>div:nth-child(2){flex:1;min-width:220px}.usb-kutu button{padding:14px 26px;font-size:15px}
.usb-kutu[hidden]{display:none}
.baglanti{display:flex;align-items:center;gap:8px;background:var(--kart);border:1px solid var(--cizgi);padding:8px 14px;border-radius:999px;font-size:13px;color:var(--soluk)}
.nokta{width:9px;height:9px;border-radius:50%;background:var(--kirmizi);display:inline-block}
.nokta.acik{background:var(--yesil);box-shadow:0 0 0 4px #22c55e22}
.pano{display:flex;justify-content:space-between;align-items:center;gap:16px 24px;flex-wrap:wrap;border-radius:18px;padding:18px 22px;margin-bottom:16px;border:1px solid;transition:background .3s,border-color .3s}
.pano.sakin{background:linear-gradient(135deg,#06301c,#0b1d17);border-color:#166534}
.pano.deprem{background:linear-gradient(135deg,#8f1d1d,#450a0a);border-color:var(--kirmizi);animation:nabiz 1s infinite}
.pano.uyari{background:linear-gradient(135deg,#7c3a0b,#3b1d06);border-color:var(--turuncu)}
.pano.kalibre{background:linear-gradient(135deg,#1e3a8a,#0c1a3f);border-color:#3b82f6}
@keyframes nabiz{50%{box-shadow:0 0 0 6px #ef444433,0 0 44px #ef444466}}
.pano-sol{display:flex;align-items:center;gap:16px;min-width:0}
.pano-ikon{width:58px;height:58px;border-radius:50%;display:grid;place-items:center;font-size:30px;font-weight:800;background:#ffffff17;flex:none}
.pano.uyari .pano-ikon{animation:yanson 1s steps(2) infinite}
@keyframes yanson{50%{background:#f59e0b88}}
.pano-baslik{font-size:28px;font-weight:800;letter-spacing:.6px}
.pano-alt{color:#f1f5f9cc;font-size:14px;margin-top:4px;max-width:620px}
.pano-sag{display:flex;gap:22px;align-items:center}
.sayac{text-align:center;min-width:86px}
.sayac span{display:block;font-size:12px;color:#e2e8f0aa}
.sayac b{font-size:23px;font-variant-numeric:tabular-nums}
.seviye3{display:flex;gap:5px;align-items:flex-end;justify-content:center;height:42px}
.seviye3 i{width:13px;border-radius:4px;background:#ffffff22}
.seviye3 i:nth-child(1){height:40%}.seviye3 i:nth-child(2){height:70%}.seviye3 i:nth-child(3){height:100%}
.seviye3 i.dolu:nth-child(1){background:#facc15}.seviye3 i.dolu:nth-child(2){background:#fb923c}.seviye3 i.dolu:nth-child(3){background:var(--kirmizi)}
.duzen{display:grid;grid-template-columns:minmax(0,1fr) 380px;gap:16px;align-items:start}
.ana{display:flex;flex-direction:column;gap:16px;min-width:0}
.kutu{background:var(--kart);border:1px solid var(--cizgi);border-radius:16px;padding:14px 16px}
.kutu-bas{display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap;margin-bottom:10px}
h2{font-size:15px;margin:0;font-weight:650}
.leg{color:var(--soluk);font-size:12px}
.leg i{display:inline-block;width:10px;height:10px;border-radius:2px;margin:0 4px 0 10px;vertical-align:-1px}
canvas{display:block;width:100%;border-radius:10px;background:#0a1222}
#c{height:290px}
.ikili{display:grid;grid-template-columns:290px minmax(0,1fr);gap:16px}
#pusula{height:250px;max-width:250px;margin:0 auto}
#eksen{height:250px}
.kucuk{color:var(--soluk);font-size:13px;text-align:center;margin-top:8px;min-height:18px}
.kartlar{display:grid;grid-template-columns:repeat(auto-fill,minmax(165px,1fr));gap:12px}
.kart{background:var(--kart);border:1px solid var(--cizgi);border-radius:14px;padding:12px 14px}
.kart span{font-size:12px;color:var(--soluk)}
.kart b{display:block;font-size:20px;margin-top:4px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;font-variant-numeric:tabular-nums}
.ayar-izgara{display:grid;grid-template-columns:repeat(auto-fit,minmax(210px,1fr));gap:14px 20px}
.ayar label{display:flex;justify-content:space-between;font-size:13px;color:#cbd5e1;margin-bottom:7px}
.ayar label span{color:var(--soluk)}
.ipucu{display:flex;justify-content:space-between;font-size:11px;color:#64748b;margin-top:2px}
input[type=range]{width:100%;accent-color:var(--mavi)}
.wifi-yazi{margin:0 0 10px;font-size:12.5px;color:var(--soluk);line-height:1.55}.wifi-yazi b{color:var(--yazi)}
.wifi-ac summary{cursor:pointer;font-size:13px;font-weight:650;color:#7dd3fc;padding:4px 0;list-style:none}.wifi-ac summary::before{content:"▸ "}.wifi-ac[open] summary::before{content:"▾ "}
.wifi-form{display:flex;flex-direction:column;gap:8px;margin-top:8px}
.wifi-form input{width:100%;box-sizing:border-box;background:var(--kart2);color:var(--yazi);border:1px solid var(--cizgi);border-radius:10px;padding:9px 10px;font:inherit;font-size:14px}
.wifi-satir{display:flex;gap:8px}.wifi-satir>*:first-child{flex:1;min-width:0}
.rozet.kapali{background:#64748b33;color:#cbd5e1}.rozet.bekle{background:#f59e0b22;color:#fcd34d}
select{width:100%;background:var(--kart2);color:var(--yazi);border:1px solid var(--cizgi);border-radius:10px;padding:9px 10px;font:inherit;font-size:14px}
.dugmeler{display:flex;gap:10px;flex-wrap:wrap;margin-top:16px}
button{font:inherit;font-size:14px;font-weight:650;border:0;border-radius:10px;padding:10px 16px;cursor:pointer;transition:transform .1s,filter .2s}
button:hover{filter:brightness(1.12)}button:active{transform:scale(.97)}
.b-kirmizi{background:var(--kirmizi);color:#fff}.b-turuncu{background:var(--turuncu);color:#1f1300}.b-mavi{background:var(--mavi);color:#04121f}.b-mor{background:#a78bfa;color:#140b2e}
.b-gri{background:var(--kart2);color:var(--yazi);border:1px solid var(--cizgi);padding:6px 10px;font-size:12px}
.uyari-bant{background:#7c2d12;border:1px solid #f97316;color:#fed7aa;border-radius:12px;padding:10px 14px;font-weight:600}
.not{color:#64748b;font-size:12px;line-height:1.6;margin:0}
.yan{display:flex;flex-direction:column;gap:16px;min-width:0}
.yan-arac{display:flex;gap:6px;align-items:center;flex-wrap:wrap;font-size:12px;color:var(--soluk);margin-bottom:12px}
.yan-arac label{display:flex;align-items:center;gap:5px;cursor:pointer}
.bosluk{flex:1}
#olaySay{font-size:12px;color:var(--soluk)}
.canli{border-radius:12px;padding:10px 12px;margin-bottom:12px;font-size:13px;font-weight:650;color:#fff}
.canli.c-dep{background:#7f1d1d;border:1px solid var(--kirmizi);animation:nabiz 1s infinite}
.canli.c-uy{background:#78350f;border:1px solid var(--turuncu)}
.gunluk{list-style:none;margin:0;padding:0 4px 0 0;overflow-y:auto;flex:1;min-height:160px}
.gunluk li{display:flex;gap:11px;position:relative;padding:0 0 15px}
.gunluk li:not(:last-child)::before{content:"";position:absolute;left:6px;top:17px;bottom:0;width:2px;background:var(--cizgi)}
.nk{width:14px;height:14px;border-radius:50%;flex:none;margin-top:3px;border:3px solid var(--kart);box-shadow:0 0 0 2px currentColor;background:currentColor}
.ic{flex:1;min-width:0}
.ust2{display:flex;justify-content:space-between;gap:8px;font-size:13px}
.ust2 b{color:var(--yazi)}
.ust2 time{color:var(--soluk);font-variant-numeric:tabular-nums;white-space:nowrap;font-size:12px}
.ust2 em{font-style:normal;font-size:11px;background:#334155;border-radius:6px;padding:1px 6px;margin-left:6px;color:#cbd5e1;font-weight:500}
.det{color:var(--soluk);font-size:12px;margin-top:3px;line-height:1.5}
.cip{display:inline-block;background:var(--kart2);border:1px solid var(--cizgi);border-radius:6px;padding:1px 7px;margin:3px 4px 0 0;color:#cbd5e1}
.k5{color:#ef4444}.k0{color:#f59e0b}.k4{color:#94a3b8}.k6{color:#22c55e}.k1{color:#a78bfa}.k2{color:#fb923c}.k3,.k7,.k8{color:#38bdf8}
.gunluk li.k5 .ust2 b{color:#fca5a5}
.bos{color:var(--soluk);font-size:13px;line-height:1.6}
footer.bilgi{display:flex;flex-wrap:wrap;gap:6px;margin-top:16px;font-size:12px}
footer.bilgi .cip{color:var(--soluk);margin:0}
.ozet{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:14px;margin-bottom:16px}
.ozet-kart{display:flex;align-items:center;gap:14px;background:var(--kart);border:1px solid var(--cizgi);border-radius:16px;padding:14px 16px;position:relative;overflow:hidden}
.ozet-kart::after{content:"";position:absolute;right:-34px;bottom:-46px;width:120px;height:120px;border-radius:50%;background:var(--r);opacity:.09}
.ozet-kart>div:last-child{min-width:0}
.ozet-kart span{display:block;font-size:12px;color:var(--soluk)}
.ozet-kart b{display:block;font-size:22px;margin-top:3px;font-variant-numeric:tabular-nums;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.ik{width:42px;height:42px;border-radius:12px;display:grid;place-items:center;flex:none;background:var(--rs);color:var(--r)}
.ik svg,.bi{width:22px;height:22px;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}
.r-mavi{--r:#38bdf8;--rs:#38bdf822}.r-kirmizi{--r:#ef4444;--rs:#ef444422}.r-turuncu{--r:#f59e0b;--rs:#f59e0b22}.r-mor{--r:#a78bfa;--rs:#a78bfa22}.r-yesil{--r:#22c55e;--rs:#22c55e22}.r-sari{--r:#facc15;--rs:#facc1522}
.ikili2{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1.25fr);gap:16px}
.satirlar{display:flex;flex-direction:column;gap:9px}
.satir{display:flex;align-items:center;gap:12px;background:var(--kart2);border:1px solid var(--cizgi);border-radius:12px;padding:8px 12px}
.satir .ik{width:34px;height:34px;border-radius:10px}
.satir .ik svg{width:18px;height:18px}
.satir span{flex:1;font-size:13px;color:var(--soluk)}
.satir b{font-size:17px;font-variant-numeric:tabular-nums;white-space:nowrap}
.rozet{font-size:11px;background:#22c55e22;color:#86efac;border-radius:999px;padding:2px 9px}
.ikili2 .ayar-izgara{grid-template-columns:repeat(auto-fit,minmax(170px,1fr));gap:16px 18px}
.dugme-izgara{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.dugme-izgara button{display:flex;align-items:center;justify-content:center;gap:8px;padding:12px 10px;font-size:13px}
.dugme-izgara .bi{width:18px;height:18px}
.gunluk-kutu{display:flex;flex-direction:column;min-height:0}
.akis-kutu{margin-top:16px}
.akis{list-style:none;margin:0 0 12px;padding:0;display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:24px}
.akis li{position:relative;background:var(--kart2);border:1px solid var(--cizgi);border-top:3px solid var(--r);border-radius:12px;padding:12px 14px;transition:box-shadow .3s,transform .3s}
.akis li b{display:block;color:var(--r);font-size:14px;margin-bottom:4px}
.akis li span{font-size:12px;color:var(--soluk);line-height:1.5}
.akis li:not(:last-child)::after{content:"›";position:absolute;right:-17px;top:50%;transform:translateY(-50%);color:#475569;font-size:24px;font-weight:700}
.akis li.aktif{box-shadow:0 0 0 2px var(--r),0 0 26px var(--rs);transform:translateY(-3px)}
@media(min-width:1101px){.yan{position:sticky;top:16px;max-height:calc(100vh - 32px)}.gunluk-kutu{flex:1}}
@media(max-width:900px){.ozet{grid-template-columns:repeat(2,minmax(0,1fr))}.akis{grid-template-columns:1fr 1fr}.akis li:nth-child(2)::after{display:none}}
@media(max-width:820px){.ikili2{grid-template-columns:1fr}}
@media(max-width:520px){.ozet{gap:10px}.ozet-kart{padding:12px;gap:10px}.ozet-kart b{font-size:16px;white-space:normal}.ozet .ik{width:34px;height:34px}}
@media(max-width:1100px){.duzen{grid-template-columns:1fr}.gunluk{max-height:460px}}
@media(max-width:720px){.ikili{grid-template-columns:1fr}.pano-baslik{font-size:22px}.sayfa{padding:12px}}
</style></head><body><div class="sayfa">
<header class="ust">
 <div class="marka">
  <svg class="logo" viewBox="0 0 48 48" aria-hidden="true"><defs><linearGradient id="lg" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#f97316"/><stop offset="1" stop-color="#dc2626"/></linearGradient></defs><rect width="48" height="48" rx="12" fill="url(#lg)"/><path d="M5 26h8l3-9 5 20 5-26 5 22 3-7h9" fill="none" stroke="#fff" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/></svg>
  <div><h1>Deprem Dedektörü</h1><div class="alt">IoT sarsıntı algılama ve uyarı sistemi · NodeMCU + MPU6050</div></div>
 </div>
 <div class="baglanti"><span class="nokta" id="bagNokta"></span><span id="ag">bağlanıyor...</span></div>
</header>

<section class="kutu usb-kutu" id="usbKutu" hidden>
 <div class="ik"><svg viewBox="0 0 24 24"><path d="M12 3v14M12 3l-3 3M12 3l3 3M7 10v3l5 3 5-3v-3M12 21a1.5 1.5 0 1 0 0-.01"/></svg></div>
 <div><h2>Kartı USB kablosuyla bağlayın</h2><p id="usbYazi">Kabloyu takın, sonra “USB ile bağlan”a basıp listeden kartı seçin (USB-SERIAL CH340). Bilgisayarın interneti kesilmez.</p></div>
 <button class="b-mavi" id="usbDugme">USB ile bağlan</button>
</section>

<section id="pano" class="pano sakin">
 <div class="pano-sol"><div class="pano-ikon" id="panoIkon">✓</div>
  <div><div class="pano-baslik" id="panoBaslik">SAKİN</div><div class="pano-alt" id="panoAlt">Sensör dinlemede, sarsıntı yok.</div></div></div>
 <div class="pano-sag">
  <div class="sayac"><span id="panoSureAd">Süre</span><b id="panoSure">-</b></div>
  <div class="sayac"><span>Şiddet (MMI)</span><b id="panoSiddet">-</b></div>
  <div class="sayac"><span>Seviye</span><div class="seviye3" id="seviye3"><i></i><i></i><i></i></div></div>
 </div>
</section>

<div class="ozet">
 <div class="ozet-kart r-mavi"><div class="ik"><svg viewBox="0 0 24 24"><path d="M2 12h4l2-6 4 12 2-6h8"/></svg></div><div><span>Anlık titreşim</span><b id="anlik">-</b></div></div>
 <div class="ozet-kart r-kirmizi"><div class="ik"><svg viewBox="0 0 24 24"><path d="M12 20V5M5 12l7-7 7 7"/></svg></div><div><span>Son depremin en yüksek ivmesi</span><b id="pga">-</b></div></div>
 <div class="ozet-kart r-turuncu"><div class="ik"><svg viewBox="0 0 24 24"><path d="M4 17a8 8 0 1 1 16 0M12 17l4-5"/></svg></div><div><span>Tahmini şiddet (MMI)</span><b id="mmi">-</b></div></div>
 <div class="ozet-kart r-mor"><div class="ik"><svg viewBox="0 0 24 24"><path d="M2 12Q5 3 8 12T14 12T20 12"/></svg></div><div><span>Titreşim frekansı</span><b id="frek">-</b></div></div>
</div>

<div class="duzen">
<main class="ana">
 <div id="uyari" class="uyari-bant" hidden></div>
 <section class="kutu"><div class="kutu-bas"><h2>Canlı titreşim</h2><span class="leg"><i style="background:#38bdf8"></i>titreşim <i style="background:#f59e0b"></i>alarm eşiği</span></div><canvas id="c"></canvas></section>
 <div class="ikili">
  <section class="kutu"><div class="kutu-bas"><h2>Sarsıntı yönü</h2></div><canvas id="pusula"></canvas><div class="kucuk" id="yonYazi">-</div></section>
  <section class="kutu"><div class="kutu-bas"><h2>3 eksen ivme</h2><span class="leg"><i style="background:#f87171"></i>X <i style="background:#4ade80"></i>Y <i style="background:#60a5fa"></i>Z (yukarı-aşağı)</span></div><canvas id="eksen"></canvas></section>
 </div>
 <div class="ikili2">
  <section class="kutu"><div class="kutu-bas"><h2>Sensör durumu</h2><span class="rozet" id="sensorAd">MPU6050</span></div>
   <div class="satirlar">
    <div class="satir r-turuncu"><div class="ik"><svg viewBox="0 0 24 24"><path d="M10 14V5a2 2 0 1 1 4 0v9a4 4 0 1 1-4 0z"/></svg></div><span>Sensör sıcaklığı</span><b id="sic">-</b></div>
    <div class="satir r-yesil"><div class="ik"><svg viewBox="0 0 24 24"><path d="M4 20h16M4 20 16 6M10 20a6 6 0 0 0-2-4.5"/></svg></div><span>Eğim (X / Y)</span><b id="egim">-</b></div>
    <div class="satir r-mor"><div class="ik"><svg viewBox="0 0 24 24"><path d="M20 12a8 8 0 1 1-2.3-5.7M20 4v5h-5"/></svg></div><span>Dönme hızı (jiroskop)</span><b id="donme">-</b></div>
    <div class="satir r-sari"><div class="ik"><svg viewBox="0 0 24 24"><path d="M3 12h4M10 12h4M17 12h4M12 3v5M12 16v5"/></svg></div><span>Alarm eşiği</span><b id="esikYazi">-</b></div>
   </div></section>
  <section class="kutu"><div class="kutu-bas"><h2>Ayarlar</h2></div>
   <div class="ayar-izgara">
    <div class="ayar"><label>Hassasiyet (eşik) <span id="esikDeger">-</span></label><input id="esik" type="range" min="0.005" max="0.2" step="0.005"><div class="ipucu"><span>çok hassas</span><span>az hassas</span></div></div>
    <div class="ayar"><label>Ses seviyesi <span id="seviyeYazi">-</span></label><input id="seviye" type="range" min="5" max="100" step="5"><div class="ipucu"><span>kısık</span><span>yüksek</span></div></div>
    <div class="ayar"><label>Alarm sesi</label><select id="ses"><option value="7">Şiddete göre (artan)</option><option value="0">Siren</option><option value="5">Polis sireni</option><option value="6">Yükselen alarm</option><option value="1">Hızlı bip</option><option value="2">İki ton</option><option value="4">Sürekli (tam ses)</option><option value="3">Sessiz (sadece ışık)</option></select></div>
    <div class="ayar"><label>Sarsıntı durunca uyarı ışığı</label><select id="sure"><option value="10">10 sn yansın</option><option value="30">30 sn yansın</option><option value="60">1 dk yansın</option><option value="300">5 dk yansın</option><option value="0">Butona basana kadar</option></select></div>
   </div></section>
 </div>
</main>

<aside class="yan">
 <section class="kutu"><div class="kutu-bas"><h2>Hızlı kontrol</h2></div>
  <div class="dugme-izgara">
   <button class="b-kirmizi" onclick="git('/sim?sn=8')"><svg class="bi" viewBox="0 0 24 24"><path d="M2 12h4l2-6 4 12 2-6h8"/></svg> Deprem simülasyonu</button>
   <button class="b-turuncu" onclick="git('/sustur')"><svg class="bi" viewBox="0 0 24 24"><path d="M4 9h4l5-4v14l-5-4H4zM17 9l4 6M21 9l-4 6"/></svg> Sustur / ışığı kapat</button>
   <button class="b-mavi" onclick="git('/test')"><svg class="bi" viewBox="0 0 24 24"><path d="M4 9h4l5-4v14l-5-4H4zM17 8a5 5 0 0 1 0 8"/></svg> Sesi dene</button>
   <button class="b-mor" onclick="git('/kalibre')"><svg class="bi" viewBox="0 0 24 24"><path d="M20 12a8 8 0 1 1-2.3-5.7M20 4v5h-5"/></svg> Kalibre et</button>
  </div></section>
 <section class="kutu"><div class="kutu-bas"><h2>WiFi · deprem.local</h2><span class="rozet kapali" id="wifiRozet">-</span></div>
  <p class="wifi-yazi" id="wifiYazi">-</p>
  <details class="wifi-ac" id="wifiAc"><summary>WiFi ağı seç</summary>
   <div class="wifi-form">
    <div class="wifi-satir"><select id="wifiListe"><option value="">Ağlar aranıyor…</option></select><button class="b-gri" id="wifiTara" type="button">Yenile</button></div>
    <input id="wifiAd" placeholder="Ağ adı" maxlength="32" autocomplete="off" spellcheck="false">
    <input id="wifiSifre" type="password" placeholder="Şifre" maxlength="64" autocomplete="off">
    <div class="wifi-satir"><button class="b-mavi" id="wifiBaglan" type="button">Bağlan</button><button class="b-gri" id="wifiUnut" type="button">Unut</button></div>
   </div></details>
 </section>
 <section class="kutu"><div class="kutu-bas"><h2>Telegram bildirimi</h2><span class="rozet kapali" id="tgRozet">kapalı</span></div>
  <p class="wifi-yazi" id="tgYazi">-</p>
  <details class="wifi-ac" id="tgAc"><summary>Bot anahtarı gir</summary>
   <div class="wifi-form">
    <input id="tgAnahtar" type="password" placeholder="BotFather'ın verdiği anahtar (123456:ABC...)" maxlength="63" autocomplete="off" spellcheck="false">
    <div class="wifi-satir"><button class="b-mavi" id="tgKaydet" type="button">Kaydet</button><button class="b-gri" id="tgKapat" type="button">Kapat</button></div>
   </div></details>
 </section>
 <section class="kutu"><div class="kutu-bas"><h2>Bulut: Blynk + ThingSpeak</h2><span class="rozet kapali" id="blRozet">kapalı</span></div>
  <p class="wifi-yazi" id="blYazi">-</p>
  <details class="wifi-ac" id="blAc"><summary>Anahtarları gir</summary>
   <div class="wifi-form">
    <input id="blAnahtar" type="password" placeholder="Blynk cihaz anahtarı (Auth Token)" maxlength="35" autocomplete="off" spellcheck="false">
    <input id="tsAnahtar" type="password" placeholder="ThingSpeak Write API Key" maxlength="19" autocomplete="off" spellcheck="false">
    <div class="wifi-satir"><button class="b-mavi" id="blKaydet" type="button">Kaydet</button><button class="b-gri" id="blKapat" type="button">Kapat</button></div>
   </div></details>
 </section>
 <section class="kutu gunluk-kutu">
  <div class="kutu-bas"><h2>Olay günlüğü</h2><span id="olaySay"></span></div>
  <div class="yan-arac"><label><input type="checkbox" id="sadeceDeprem"> Sadece depremler</label><span class="bosluk"></span><button class="b-gri" id="csv">CSV indir</button><button class="b-gri" id="temizle">Temizle</button></div>
  <div id="canli"></div>
  <ol id="gunluk" class="gunluk"></ol>
 </section>
</aside>
</div>

<section class="kutu akis-kutu"><div class="kutu-bas"><h2>Nasıl çalışır?</h2><span class="leg">Tahtadaki buton: kısa bas = sustur / ışığı kapat · 2 sn basılı tut = kalibre et</span></div>
 <ol class="akis">
  <li data-a="0" class="r-yesil"><b>1 · Sakin</b><span>Sensör saniyede 100 kez ölçer ve titreşimi eşikle karşılaştırır.</span></li>
  <li data-a="1" class="r-kirmizi"><b>2 · Deprem</b><span>Sarsıntı 0,2 sn sürerse alarm çalar (duvarın hafif sallanması bile yeter), ışık hızlı yanıp söner. Tek bir vuruş alarm vermez.</span></li>
  <li data-a="2" class="r-turuncu"><b>3 · Sarsıntı durdu</b><span>Ses hemen kesilir; ışık seçilen süre boyunca yanıp söner (artçı uyarısı).</span></li>
  <li data-a="4" class="r-mavi"><b>4 · Normale dönüş</b><span>Süre dolunca ya da butona basınca sistem sakine döner. Her adım günlüğe yazılır.</span></li>
 </ol>
 <p class="not">Yönler sensör kartının üzerindeki X ve Y oklarına göredir. Tahmini şiddet (MMI) ölçülen en yüksek ivmeden hesaplanır; masa testi gerçek bir depremi temsil etmez.</p>
</section>
<footer class="bilgi" id="bilgi"></footer>
</div>
<script>
// ---- USB (Web Serial) ----
// Sayfa karttan (WiFi) ya da grafik_usb.py'den degil de dosyadan / internetten acildiysa kart USB kablosuyla
// baglanir: tarayici (Chrome, Edge) seri portu kendisi okur, sayfa ayni sekilde calisir. Internet kesilmez.
const USB={gerekli:location.protocol!=='http:'||/[?&]usb=1/.test(location.search),acik:false,yazici:null,
 durum:{e:0.03,a:0,st:0,u:0,uk:-1,ad:0,sc:0,sim:0,t:0,p:0,m:0,k:0,ses:7,d:30,sl:100,sv:0,w:0,wp:0,dz:0,ag:'USB',n:0,bid:0,ut:0},
 veri:[],sira:0,olay:{},sonIstek:0};
const asilFetch=window.fetch.bind(window);
window.fetch=(u,o)=>USB.acik?usbYanit(String(u),o):USB.gerekli?Promise.reject(new Error('USB bagli degil')):asilFetch(u,o);
function usbKomut(m){if(USB.yazici)USB.yazici.write(new TextEncoder().encode(m+'\n')).catch(()=>{})}
function usbYanit(u,o){const a=new URL(u,'http://kart/'),q=a.searchParams,d=USB.durum;let j='ok';
 switch(a.pathname){
  case '/veri':{let son=+q.get('son')||0;if(son>USB.sira)son=0;const v=USB.veri.filter(t=>t[0]>son).slice(-100);
   j=Object.assign({},d,{s:USB.sira,v:v.map(t=>+t[1].toFixed(4)),x:v.map(t=>Math.round(t[2]*1000)),y:v.map(t=>Math.round(t[3]*1000)),z:v.map(t=>Math.round(t[4]*1000))});break}
  case '/durum':j=Object.assign({},d);break;
  case '/olaylar':{const son=+q.get('son')||0;j={bid:d.bid,ut:d.ut,olaylar:Object.keys(USB.olay).map(Number).sort((x,y)=>x-y).filter(k=>k>son).slice(-60).map(k=>USB.olay[k])};break}
  case '/sim':usbKomut('x'+(q.get('sn')||8));break;
  case '/ayar':[['esik','e'],['ses','b'],['sure','d'],['seviye','v']].forEach(([n,k])=>{if(q.has(n))usbKomut(k+q.get(n))});break;
  case '/wifi':{const b=new URLSearchParams(o&&o.body?String(o.body):a.search);usbKomut('n'+(b.get('ssid')||'')+(b.get('ssid')?'\t'+(b.get('sifre')||''):''));break}
  case '/telegram':{const b=new URLSearchParams(o&&o.body?String(o.body):a.search);usbKomut('g'+(b.get('token')||''));break}
  case '/tara':{const t=USB.tara;USB.tara=null;usbKomut('a');j=t&&t.aglar?t:{tariyor:1};break}
  case '/bulut':{const b=new URLSearchParams(o&&o.body?String(o.body):a.search);if(b.has('blynk'))usbKomut('k'+b.get('blynk'));if(b.has('ts'))usbKomut('h'+b.get('ts'));break}
  case '/sustur':usbKomut('s');break;
  case '/kalibre':usbKomut('c');break;
  case '/test':usbKomut('t');break;
 }
 return Promise.resolve(new Response(typeof j==='string'?j:JSON.stringify(j),{headers:{'Content-Type':'application/json'}}))}
function usbSatir(l){try{
 if(l.startsWith('titresim:')){const p={};for(const x of l.split(',')){const i=x.indexOf(':');p[x.slice(0,i)]=parseFloat(x.slice(i+1))}
  if(isNaN(p.titresim))return;
  USB.veri.push([++USB.sira,p.titresim,p.x||0,p.y||0,p.z||0]);if(USB.veri.length>200)USB.veri.splice(0,USB.veri.length-200);
  if(!isNaN(p.esik))USB.durum.e=p.esik;return}
 if(l.startsWith('#O ')){const o=JSON.parse(l.slice(3));USB.olay[o.no]=o;return}
 if(l.startsWith('#A ')){USB.tara=JSON.parse(l.slice(3));return}
 if(l.startsWith('#Y ')||l.startsWith('#J ')){const j=JSON.parse(l.slice(3)),liste=j.olaylar||[];delete j.olaylar;
  if('bid' in j&&j.bid!==USB.durum.bid)USB.olay={};   // kart yeniden basladi
  Object.assign(USB.durum,j);USB.durum.ag='USB';
  for(const o of liste)USB.olay[o.no]=o;
  const ks=Object.keys(USB.olay).map(Number),enb=ks.length?Math.max(...ks):0;
  if((USB.durum.n||0)>enb&&Date.now()-USB.sonIstek>2000){USB.sonIstek=Date.now();usbKomut('j')}}  // eksik olaylari iste
}catch(e){}}
function usbGoster(){const k=document.getElementById('usbKutu');if(k)k.hidden=!USB.gerekli||USB.acik}
async function usbBaglan(port){
 if(USB.acik)return;
 try{if(!port)port=await navigator.serial.requestPort();
  await port.open({baudRate:115200});
  USB.yazici=port.writable.getWriter();USB.acik=true;usbGoster();
  setTimeout(()=>usbKomut('j'),300);   // durum + olay gunlugunu hemen iste
  const okuyucu=port.readable.pipeThrough(new TextDecoderStream()).getReader();let tampon='';
  for(;;){const {value,done}=await okuyucu.read();if(done)break;tampon+=value;let i;
   while((i=tampon.indexOf('\n'))>=0){usbSatir(tampon.slice(0,i).trim());tampon=tampon.slice(i+1)}
   if(tampon.length>4000)tampon=''}
 }catch(e){console.warn('USB:',e.message);
  if(e.name==='InvalidStateError'||e.name==='NetworkError')document.getElementById('usbYazi').textContent='Port açılamadı: kart başka bir programda açık olabilir (Arduino IDE seri monitör vb.). Onu kapatıp tekrar deneyin.'}
 USB.acik=false;USB.yazici=null;usbGoster()}
function usbHazirla(){usbGoster();if(!USB.gerekli)return;
 const d=document.getElementById('usbDugme');
 if(!('serial' in navigator)){d.disabled=true;d.textContent='Desteklenmiyor';
  document.getElementById('usbYazi').textContent='Bu tarayıcı USB bağlantısını desteklemiyor. Sayfayı Google Chrome ya da Microsoft Edge ile açın. (Telefondan: “Deprem” WiFi ağına bağlanın.)';return}
 d.addEventListener('click',()=>usbBaglan());
 navigator.serial.addEventListener('connect',e=>usbBaglan(e.target));   // kablo yeniden takilinca kendiliginden baglan
 navigator.serial.getPorts().then(p=>{if(p.length)usbBaglan(p[0])})}   // daha once izin verildiyse tiklamadan baglan
const $=i=>document.getElementById(i);
const c=$('c'),x=c.getContext('2d'),pc=$('pusula'),pk=pc.getContext('2d'),ek=$('eksen'),ekx=ek.getContext('2d'),N=300;
let d=[],X=[],Y=[],Z=[],son=0,esik=0.03,ayarlandi=false,yon={w:0,wp:0,dz:0},st=0;
const ROMA=['','I','II','III','IV','V','VI','VII','VIII','IX','X'],MAD=['','Hissedilmez','Çok zayıf','Zayıf','Hafif','Orta','Kuvvetli','Çok kuvvetli','Ağır','Şiddetli','Çok şiddetli'];
function mmi(g){const a=g*980.665;if(a<=0)return 1;let m=3.66*Math.log10(a)-1.66;if(m<5)m=2.20*Math.log10(a)+1.0;return Math.max(1,Math.min(10,Math.round(m)))}
function yonAdi(w){w=((w%180)+180)%180;return w<22.5||w>=157.5?'X ekseni boyunca':w<67.5?'Çapraz (+X/+Y)':w<112.5?'Y ekseni boyunca':'Çapraz (−X/+Y)'}
function git(u){fetch(u,{method:'POST'})}
function boyut(){[c,pc,ek].forEach(k=>{k.width=k.clientWidth*devicePixelRatio;k.height=k.clientHeight*devicePixelRatio});hepsiniCiz()}
function hepsiniCiz(){ciz();cizPusula();cizEksen()}
function ciz(){const w=c.width,h=c.height,r=devicePixelRatio;x.clearRect(0,0,w,h);
 const ust=Math.max(esik*4,...d,0.02)*1.1;x.font=(11*r)+'px system-ui';
 for(let i=0;i<=4;i++){const v=ust*i/4,y=h-v/ust*h;x.strokeStyle='rgba(148,163,184,.12)';x.lineWidth=1;x.beginPath();x.moveTo(0,y);x.lineTo(w,y);x.stroke();if(i){x.fillStyle='#64748b';x.fillText(v.toFixed(3)+' g',6*r,y+13*r)}}
 const ey=h-esik/ust*h;x.strokeStyle='#f59e0b';x.setLineDash([8*r,6*r]);x.lineWidth=1.6*r;x.beginPath();x.moveTo(0,ey);x.lineTo(w,ey);x.stroke();x.setLineDash([]);
 x.fillStyle='#f59e0b';x.fillText('eşik',w-32*r,ey-6*r);
 if(!d.length)return;const bas=N-d.length,renk=st==1?'239,68,68':'56,189,248';
 x.beginPath();d.forEach((v,i)=>{const px=(bas+i)/(N-1)*w,py=h-v/ust*h;i?x.lineTo(px,py):x.moveTo(px,py)});
 x.strokeStyle='rgb('+renk+')';x.lineWidth=2*r;x.lineJoin='round';x.stroke();
 const g=x.createLinearGradient(0,0,0,h);g.addColorStop(0,'rgba('+renk+',.35)');g.addColorStop(1,'rgba('+renk+',0)');
 x.lineTo(w,h);x.lineTo(bas/(N-1)*w,h);x.closePath();x.fillStyle=g;x.fill()}
function cizPusula(){const w=pc.width,h=pc.height,r=devicePixelRatio,mx=w/2,my=h/2,R=Math.min(w,h)/2-24*r;pk.clearRect(0,0,w,h);
 pk.strokeStyle='#22314d';pk.lineWidth=1.5*r;[R,R/2].forEach(a=>{pk.beginPath();pk.arc(mx,my,a,0,7);pk.stroke()});
 pk.beginPath();pk.moveTo(mx-R,my);pk.lineTo(mx+R,my);pk.moveTo(mx,my-R);pk.lineTo(mx,my+R);pk.stroke();
 pk.fillStyle='#8a9bb5';pk.font='bold '+(13*r)+'px system-ui';pk.textAlign='center';pk.textBaseline='middle';
 pk.fillText('+X',mx+R+13*r,my);pk.fillText('−X',mx-R-13*r,my);pk.fillText('+Y',mx,my-R-12*r);pk.fillText('−Y',mx,my+R+12*r);
 const n=Math.min(40,X.length),sx=X.slice(-n),sy=Y.slice(-n),ol=Math.max(esik*2,0.02,...sx.map(Math.abs),...sy.map(Math.abs));
 sx.forEach((v,i)=>{pk.fillStyle='rgba(56,189,248,'+(0.15+0.85*i/Math.max(1,n-1))+')';pk.beginPath();pk.arc(mx+v/ol*R,my-sy[i]/ol*R,3*r,0,7);pk.fill()});
 if(yon.wp>esik*0.5){const t=yon.w*Math.PI/180,L=R*0.92;pk.strokeStyle='#f59e0b';pk.lineWidth=5*r;pk.lineCap='round';pk.beginPath();pk.moveTo(mx-Math.cos(t)*L,my+Math.sin(t)*L);pk.lineTo(mx+Math.cos(t)*L,my-Math.sin(t)*L);pk.stroke();
  $('yonYazi').textContent=yonAdi(yon.w)+' · '+yon.w.toFixed(0)+'° · dikey pay %'+yon.dz}
 else $('yonYazi').textContent='Sakin. Sallayınca turuncu çizgi yönü gösterir.'}
function cizEksen(){const w=ek.width,h=ek.height,r=devicePixelRatio,o=h/2;ekx.clearRect(0,0,w,h);
 const ust=Math.max(esik*2,0.02,...X.map(Math.abs),...Y.map(Math.abs),...Z.map(Math.abs))*1.1;
 ekx.strokeStyle='#22314d';ekx.lineWidth=1;ekx.beginPath();ekx.moveTo(0,o);ekx.lineTo(w,o);ekx.stroke();
 ekx.fillStyle='#64748b';ekx.font=(11*r)+'px system-ui';ekx.fillText('+'+ust.toFixed(3)+' g',6*r,15*r);ekx.fillText('−'+ust.toFixed(3)+' g',6*r,h-7*r);
 [[X,'#f87171'],[Y,'#4ade80'],[Z,'#60a5fa']].forEach(([a,renk])=>{ekx.strokeStyle=renk;ekx.lineWidth=1.6*r;ekx.beginPath();const bas=N-a.length;
  a.forEach((v,i)=>{const px=(bas+i)/(N-1)*w,py=o-v/ust*o;i?ekx.lineTo(px,py):ekx.moveTo(px,py)});ekx.stroke()})}
function panoGuncelle(j){st=j.st||0;$('pano').className='pano '+['sakin','deprem','uyari','kalibre'][st];
 const sim=j.sim?' (simülasyon)':'',sv=['','HAFİF','ORTA','ŞİDDETLİ'][j.sv||0];let b,a,i;
 if(st==1){b='DEPREM! '+sv+sim;a=(j.m?'Ses susturuldu, ışık yanıp sönüyor. ':'Alarm çalıyor, ışık yanıp sönüyor. ')+'Çök, kapan, tutun!';i='!'}
 else if(st==2){b='SARSINTI DURDU';a='Ses kesildi. Artçı sarsıntılara karşı uyarı ışığı yanıp sönüyor'+(j.uk>=0?' ('+j.uk+' sn).':' (butona basana kadar).');i='!'}
 else if(st==3){b='KALİBRE EDİLİYOR';a='2 saniye masaya dokunmayın, sensör sıfırlanıyor.';i='↻'}
 else{b='SAKİN';a='Sensör dinlemede, sarsıntı yok.';i='✓'}
 $('panoBaslik').textContent=b;$('panoAlt').textContent=a;$('panoIkon').textContent=i;
 $('panoSureAd').textContent=st==2?'Işık kalan':'Süre';
 $('panoSure').textContent=st==1?(j.ad/1000).toFixed(1)+' sn':(st==2?(j.uk>=0?j.uk+' sn':'∞'):'-');
 $('panoSiddet').textContent=(st==1||st==2)&&j.p>0?ROMA[mmi(j.p)]:'-';
 document.querySelectorAll('#seviye3 i').forEach((e,k)=>e.classList.toggle('dolu',st==1&&k<(j.sv||0)));
 document.querySelectorAll('.akis li').forEach(e=>e.classList.toggle('aktif',+e.dataset.a===st));
 document.title=st==1?'⚠ DEPREM! · Deprem Dedektörü':'Deprem Dedektörü';
 const cn=$('canli');
 if(st==1)cn.innerHTML='<div class="canli c-dep">Deprem sürüyor · '+(j.ad/1000).toFixed(1)+' sn · en yüksek '+j.p.toFixed(3)+' g'+sim+'</div>';
 else if(st==2)cn.innerHTML='<div class="canli c-uy">Sarsıntı durdu · uyarı ışığı yanıyor'+(j.uk>=0?' ('+j.uk+' sn)':'')+'</div>';
 else cn.innerHTML=''}
function ayarEsitle(j){const a=document.activeElement;  // kullanici o an degistirmiyorsa karttaki degeri goster
 if(a!==$('esik')){$('esik').value=j.e;$('esikDeger').textContent=j.e.toFixed(3)+' g'}
 if(a!==$('ses'))$('ses').value=j.ses;
 if(a!==$('sure'))$('sure').value=j.d;
 if(a!==$('seviye')){$('seviye').value=j.sl;$('seviyeYazi').textContent='%'+j.sl}}
async function al(){try{const r=await fetch('/veri?son='+son,{cache:'no-store'});const j=await r.json();
 if(j.s<son){d=[];X=[];Y=[];Z=[]}son=j.s;esik=j.e;d=d.concat(j.v).slice(-N);
 X=X.concat((j.x||[]).map(v=>v/1000)).slice(-N);Y=Y.concat((j.y||[]).map(v=>v/1000)).slice(-N);Z=Z.concat((j.z||[]).map(v=>v/1000)).slice(-N);
 yon={w:j.w||0,wp:j.wp||0,dz:j.dz||0};
 $('anlik').textContent=(d.length?d[d.length-1]:0).toFixed(3)+' g';
 $('esikYazi').textContent=j.e.toFixed(3)+' g';
 $('pga').textContent=j.p>0?j.p.toFixed(3)+' g':'-';
 if(j.p>0){const m=mmi(j.p);$('mmi').textContent=ROMA[m]+' · '+MAD[m]}else $('mmi').textContent='-';
 $('ag').textContent=j.ag;$('bagNokta').className='nokta acik';
 if(j.ut>0||/^WiFi/.test(j.ag))ayarEsitle(j);
 panoGuncelle(j);if(j.n!==undefined)olaylariAl(j);hepsiniCiz()}
 catch(e){$('ag').textContent='bağlantı yok';$('bagNokta').className='nokta'}
 setTimeout(al,100)}

// ---- Olay günlüğü: tarayıcıda saklanır, kart yeniden başlasa da silinmez ----
const TUR={0:['Sarsıntı durdu','k0'],1:['Serbest düşüş','k1'],2:['Cihaz eğildi','k2'],3:['Kalibrasyon yapıldı','k3'],4:['Alarm susturuldu','k4'],5:['DEPREM BAŞLADI','k5'],6:['Uyarı bitti · sistem normal','k6'],7:['Sistem açıldı','k7'],8:['Cihaz bağlandı','k8'],9:['WiFi ağına bağlandı','k8'],10:['Telegram bağlandı','k8'],11:['Blynk uygulaması bağlandı','k8']};
let kayit=[];try{kayit=JSON.parse(localStorage.getItem('dd_kayit')||'[]')}catch(e){kayit=[]}
let bid=localStorage.getItem('dd_bid')||'',sonNo=+(localStorage.getItem('dd_son')||0),olayMesgul=false;
function kaydet(){try{localStorage.setItem('dd_kayit',JSON.stringify(kayit));localStorage.setItem('dd_bid',bid);localStorage.setItem('dd_son',sonNo)}catch(e){}}
function saatYaz(t){const d=new Date(t),s=d.toLocaleTimeString('tr-TR');return d.toDateString()===new Date().toDateString()?s:d.toLocaleDateString('tr-TR')+' '+s}
function cip(a){return a.filter(Boolean).map(s=>'<span class="cip">'+s+'</span>').join('')}
function detay(o){switch(o.k){
 case 0:{const m=mmi(o.p);return cip([(o.s/1000).toFixed(1)+' sn sürdü',o.p.toFixed(3)+' g','MMI '+ROMA[m]+' · '+MAD[m],yonAdi(o.w)+' ('+o.w+'°)',o.f>0?o.f.toFixed(1)+' Hz':'','dikey %'+o.z])}
 case 5:return 'Alarm çaldı, ışık yanıp sönmeye başladı. Başlangıç ivmesi '+o.p.toFixed(3)+' g';
 case 4:return 'Ses kapatıldı, ışık yanmaya devam ediyor';
 case 6:return 'Uyarı ışığı söndü';
 case 1:return 'Toplam ivme sıfıra yaklaştı: cihaz düşüyor olabilir';
 case 2:return 'Cihaz '+o.t.toFixed(0)+'° eğildi';
 case 3:return 'Sensör sıfırlandı, düz duruş kaydedildi';
 case 7:return 'Kart çalışmaya başladı';
 case 8:return '“Deprem” WiFi ağına bir cihaz bağlandı'+(o.s?' (şu an '+o.s+' cihaz)':'');
 case 9:return 'Bu ağdaki bilgisayarlar artık deprem.local ile açabilir';
 case 10:return 'Deprem olunca telefona mesaj gidecek';}return ''}
function gunlukCiz(){const sadece=$('sadeceDeprem').checked,liste=kayit.filter(o=>!sadece||o.k==0||o.k==5);
 $('gunluk').innerHTML=liste.length?liste.map(o=>{const t=TUR[o.k]||['Olay','k7'];return '<li class="'+t[1]+'"><span class="nk"></span><div class="ic"><div class="ust2"><b>'+t[0]+(o.sim?'<em>simülasyon</em>':'')+'</b><time>'+saatYaz(o.zaman)+'</time></div><div class="det">'+detay(o)+'</div></div></li>'}).join('')
  :'<li class="bos">Henüz olay yok. Masayı sallayın ya da “Deprem simülasyonu”na basın.</li>';
 $('olaySay').textContent=kayit.filter(o=>o.k==5).length+' deprem · '+kayit.length+' kayıt'}
async function olaylariAl(j){if(olayMesgul)return;const b=String(j.bid);if(b!==bid){bid=b;sonNo=0}
 if(j.n<=sonNo)return;olayMesgul=true;
 try{const r=await (await fetch('/olaylar?son='+sonNo,{cache:'no-store'})).json();
  if(String(r.bid)===bid){const simdi=Date.now();let yeni=false;
   r.olaylar.forEach(o=>{const id=bid+'-'+o.no;if(!kayit.some(e=>e.id===id)){kayit.push(Object.assign({id:id,zaman:simdi-(r.ut-o.b)},o));yeni=true}if(o.no>sonNo)sonNo=o.no});
   if(yeni){kayit.sort((a,b)=>b.zaman-a.zaman);if(kayit.length>1000)kayit.length=1000;gunlukCiz()}kaydet()}
 }catch(e){}olayMesgul=false}
function sayi(v){return String(v).replace('.',',')}
function csvIndir(){const s=[['Tarih','Saat','Olay','Süre (sn)','En yüksek ivme (g)','Şiddet (MMI)','Yön (derece)','Dikey pay (%)','Frekans (Hz)','Simülasyon']];
 kayit.slice().reverse().forEach(o=>{const t=new Date(o.zaman),dp=o.k==0;s.push([t.toLocaleDateString('tr-TR'),t.toLocaleTimeString('tr-TR'),(TUR[o.k]||['Olay'])[0],dp?sayi((o.s/1000).toFixed(1)):'',dp||o.k==5?sayi(o.p.toFixed(3)):'',dp?ROMA[mmi(o.p)]:'',dp?o.w:'',dp?o.z:'',dp&&o.f>0?sayi(o.f.toFixed(1)):'',o.sim?'evet':''])});
 const a=document.createElement('a');a.href=URL.createObjectURL(new Blob(['﻿'+s.map(r=>r.join(';')).join('\r\n')],{type:'text/csv;charset=utf-8'}));a.download='deprem_gunlugu.csv';a.click()}
function sureYaz(ms){const s=Math.floor(ms/1000);return (s>=3600?Math.floor(s/3600)+' sa ':'')+Math.floor(s%3600/60)+' dk '+(s%60)+' sn'}
async function durumAl(){try{const j=await (await fetch('/durum',{cache:'no-store'})).json();
 $('sic').textContent=j.tc.toFixed(1)+' °C';
 $('egim').textContent=j.px.toFixed(1)+'° / '+j.py.toFixed(1)+'°';
 $('donme').textContent=j.r.toFixed(1)+' °/s';
 $('frek').textContent=j.f>0?j.f.toFixed(1)+' Hz':'-';
 const u=$('uyari');u.hidden=!j.egik;if(j.egik)u.textContent='Dikkat: cihaz '+j.eg.toFixed(0)+'° eğildi. Düz koyun ya da “Kalibre et”e basın.';
 const kim=j.who==104?'MPU6050':'MPU6050 uyumlu (0x'+(j.who||0).toString(16)+')';
 const sinyal=j.ap!=null?'“Deprem” ağı · '+j.ap+' cihaz bağlı':'-';
 $('sensorAd').textContent=kim+' · ±8 g · 100 Hz';
 $('bilgi').innerHTML=cip(['Sensör: '+kim,'Ölçüm: ±8 g, saniyede 100','Çalışma süresi: '+sureYaz(j.ut),'Boş bellek: '+(j.heap/1024).toFixed(0)+' KB','WiFi: '+sinyal,j.ip&&j.ip!='-'?'Adres: http://'+j.ip+'/':'']);
 wifiGoster(j);tgGoster(j);blGoster(j);
 olaylariAl(j)}catch(e){}
 setTimeout(durumAl,1000)}
$('esik').addEventListener('input',e=>{esik=+e.target.value;$('esikDeger').textContent=esik.toFixed(3)+' g';$('esikYazi').textContent=esik.toFixed(3)+' g';ciz()});
$('esik').addEventListener('change',e=>git('/ayar?esik='+e.target.value));
$('ses').addEventListener('change',e=>git('/ayar?ses='+e.target.value));
$('sure').addEventListener('change',e=>git('/ayar?sure='+e.target.value));
$('seviye').addEventListener('input',e=>$('seviyeYazi').textContent='%'+e.target.value);
$('seviye').addEventListener('change',e=>git('/ayar?seviye='+e.target.value));
$('sadeceDeprem').addEventListener('change',gunlukCiz);
$('csv').addEventListener('click',csvIndir);
$('temizle').addEventListener('click',()=>{if(confirm('Olay günlüğü bu tarayıcıdan silinsin mi?')){kayit=[];kaydet();gunlukCiz()}});
const kacir=t=>String(t).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const WIFI_ACIKLAMA='Kartı bilgisayarın bağlı olduğu WiFi ağına bağlayın: o ağdaki her bilgisayar tarayıcıya <b>deprem.local</b> yazınca bu sayfayı açar, interneti kesilmez.';
function wifiGoster(j){if(j.stb==null)return;const r=$('wifiRozet'),y=$('wifiYazi');
 if(j.stb==2){r.textContent='bağlı';r.className='rozet';y.innerHTML='Kart <b>'+kacir(j.sta)+'</b> ağında. Bu ağdaki bilgisayarlarda tarayıcıya <b>deprem.local</b> yazın'+(j.sip&&j.sip!='-'?' (ya da '+j.sip+')':'')+'.'}
 else if(j.stb==1){r.textContent='bağlanıyor…';r.className='rozet bekle';y.innerHTML='<b>'+kacir(j.sta)+'</b> ağına bağlanıyor…'}
 else{r.textContent=j.sta?'bağlanamadı':'bağlı değil';r.className='rozet kapali';y.innerHTML=(j.sta?'<b>'+kacir(j.sta)+'</b> ağına bağlanılamadı (şifre ya da ağ adı yanlış olabilir). ':'')+WIFI_ACIKLAMA}}
async function wifiTara(){const l=$('wifiListe');l.innerHTML='<option value="">Ağlar aranıyor…</option>';
 for(let i=0;i<6;i++){try{const j=await (await fetch('/tara',{cache:'no-store'})).json();
  if(j.aglar){l.innerHTML='<option value="">Listeden seçin ('+j.aglar.length+' ağ)</option>'+j.aglar.sort((a,b)=>b.g-a.g).map(a=>'<option value="'+kacir(a.ad)+'">'+kacir(a.ad)+(a.k?' 🔒':'')+'</option>').join('');return}}catch(e){}
  await new Promise(r=>setTimeout(r,2500))}
 l.innerHTML='<option value="">Ağ bulunamadı, adını elle yazın</option>'}
$('wifiYazi').innerHTML=WIFI_ACIKLAMA;
const TG_ACIKLAMA='Deprem olunca telefonunuza mesaj gelsin: Telegram\'da <b>@BotFather</b>\'a <b>/newbot</b> yazıp bir bot oluşturun, verdiği anahtarı aşağıya yapıştırın.';
function tgGoster(j){if(j.tg==null)return;const r=$('tgRozet'),y=$('tgYazi'),b=j.tgb?'<b>@'+kacir(j.tgb)+'</b>':'botunuz';
 const d=[['kapalı','kapali',TG_ACIKLAMA],
  ['internet yok','bekle','Anahtar kayıtlı. Kart internete bağlanınca (yukarıdaki WiFi kutusu) bot çalışmaya başlar.'],
  ['/start bekleniyor','bekle','Telegram\'da '+b+' botunu açıp <b>/start</b> yazın.'],
  ['bağlı','','Deprem olunca '+b+' telefonunuza yazar. Telegram komutları: /durum /gecmis /grafik /sustur /test /sim'],
  ['anahtar hatalı','kapali','Bot anahtarı geçersiz. BotFather\'ın verdiği anahtarı tekrar girin.'],
  ['bağlantı yok','bekle','Telegram\'a ulaşılamadı (internet var mı?). Kendisi tekrar deniyor.']][j.tg]||[];
 r.textContent=d[0]||'-';r.className='rozet '+(d[1]||'');y.innerHTML=d[2]||''}
$('tgYazi').innerHTML=TG_ACIKLAMA;
$('tgKaydet').addEventListener('click',()=>{const a=$('tgAnahtar').value.trim();if(!a)return $('tgAnahtar').focus();
 fetch('/telegram',{method:'POST',body:new URLSearchParams({token:a})}).catch(()=>{});
 $('tgAnahtar').value='';$('tgAc').open=false;$('tgRozet').textContent='kaydedildi';$('tgRozet').className='rozet bekle'});
$('tgKapat').addEventListener('click',()=>{if(confirm('Telegram bildirimi kapatılsın mı? (Bot anahtarı karttan silinir)'))fetch('/telegram',{method:'POST',body:new URLSearchParams({token:''})}).catch(()=>{})});
const BL_ACIKLAMA='Telefon uygulaması (<b>Blynk</b>) ve bulut veritabanı (<b>ThingSpeak</b>): anahtarları girince kart verileri buluta yazar, geçmiş grafikleri oradan izlenir. Kart internete bağlı olmalı (yukarıdaki WiFi kutusu).';
function blGoster(j){if(j.bl==null)return;const r=$('blRozet'),y=$('blYazi');
 if(!j.bl&&!j.ts){r.textContent='kapalı';r.className='rozet kapali';y.innerHTML=BL_ACIKLAMA;return}
 const B=['kapalı','internet bekleniyor','bağlanıyor','bağlı','anahtar hatalı'][j.bl]||'-',T=['kapalı','internet bekleniyor','kaydediyor','reddedildi (anahtar?)','bağlantı yok'][j.ts]||'-';
 const iyi=(!j.bl||j.bl==3)&&(!j.ts||j.ts==2);r.textContent=iyi?'bağlı':'bekliyor';r.className='rozet '+(iyi?'':'bekle');
 y.innerHTML='Blynk: <b>'+B+'</b> · ThingSpeak: <b>'+T+'</b>'+(j.tsk?' (kayıt #'+j.tsk+')':'')+'<br>Toplam sarsıntı: <b>'+(j.ss||0)+'</b> · açılıştan beri okuma: <b>'+(j.ok||0).toLocaleString('tr-TR')+'</b>'}
$('blYazi').innerHTML=BL_ACIKLAMA;
$('blKaydet').addEventListener('click',()=>{const b=$('blAnahtar').value.trim(),t=$('tsAnahtar').value.trim();if(!b&&!t)return $('blAnahtar').focus();
 const p=new URLSearchParams();if(b)p.set('blynk',b);if(t)p.set('ts',t);fetch('/bulut',{method:'POST',body:p}).catch(()=>{});
 $('blAnahtar').value='';$('tsAnahtar').value='';$('blAc').open=false;$('blRozet').textContent='kaydedildi';$('blRozet').className='rozet bekle'});
$('blKapat').addEventListener('click',()=>{if(confirm('Bulut bağlantısı kapatılsın mı? (Blynk ve ThingSpeak anahtarları karttan silinir)'))fetch('/bulut',{method:'POST',body:new URLSearchParams({blynk:'',ts:''})}).catch(()=>{})});
$('wifiAc').addEventListener('toggle',e=>{if(e.target.open)wifiTara()});
$('wifiTara').addEventListener('click',wifiTara);
$('wifiListe').addEventListener('change',e=>{if(e.target.value){$('wifiAd').value=e.target.value;$('wifiSifre').focus()}});
$('wifiBaglan').addEventListener('click',()=>{const a=$('wifiAd').value.trim();if(!a)return $('wifiAd').focus();
 fetch('/wifi',{method:'POST',body:new URLSearchParams({ssid:a,sifre:$('wifiSifre').value})}).catch(()=>{});
 $('wifiSifre').value='';$('wifiAc').open=false;$('wifiRozet').textContent='bağlanıyor…';$('wifiRozet').className='rozet bekle'});
$('wifiUnut').addEventListener('click',()=>{if(confirm('Kayıtlı WiFi ağı unutulsun mu?'))fetch('/wifi',{method:'POST',body:new URLSearchParams({ssid:''})}).catch(()=>{})});
addEventListener('resize',boyut);boyut();gunlukCiz();usbHazirla();al();durumAl();
</script></body></html>)rawliteral";
