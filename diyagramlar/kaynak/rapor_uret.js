// Deprem Dedektoru proje raporu (docx) ureticisi
const fs = require('fs');
const path = require('path');
const {
  Document, Packer, Paragraph, TextRun, ImageRun, Table, TableRow, TableCell, AlignmentType, HeadingLevel,
  WidthType, BorderStyle, ShadingType, PageOrientation, Footer, PageNumber, LevelFormat, PageBreak, VerticalAlign, LineRuleType,
  Tab, TabStopType, LeaderType,
} = require('docx');

const KOK = '/home/adem/Desktop/school/Nesnelerin İnterneti ve Uygulamaları/Proje/our';
const DIY = path.join(KOK, 'diyagramlar');
const CIKTI = path.join(KOK, 'Deprem_Dedektoru_Proje_Raporu.docx');
const FONT = 'Times New Roman';
const CM = 567;                     // 1 cm = 567 DXA
const PX_CM = 96 / 2.54;            // 1 cm = 37.8 px (ImageRun boyutu)

// ---------- yardimcilar ----------
function kosu(metin, ek = {}) {
  // **kalin**, [[sari isaretli]] ve _italik_ isaretlerini TextRun'a cevirir
  const parcalar = [];
  const re = /(\*\*[^*]+\*\*|\[\[[^\]]+\]\]|__[^_]+__)/g;
  let son = 0, m;
  while ((m = re.exec(metin))) {
    if (m.index > son) parcalar.push(new TextRun({ text: metin.slice(son, m.index), ...ek }));
    const t = m[0];
    if (t.startsWith('**')) parcalar.push(new TextRun({ text: t.slice(2, -2), bold: true, ...ek }));
    else if (t.startsWith('[[')) parcalar.push(new TextRun({ text: t.slice(2, -2), highlight: 'yellow', bold: true, ...ek }));
    else parcalar.push(new TextRun({ text: t.slice(2, -2), italics: true, ...ek }));
    son = m.index + t.length;
  }
  if (son < metin.length) parcalar.push(new TextRun({ text: metin.slice(son), ...ek }));
  return parcalar;
}
const P = (metin, o = {}) => new Paragraph({ children: kosu(metin, o.run || {}), alignment: o.hiza || AlignmentType.JUSTIFIED,
  spacing: { after: o.sonra ?? 100 }, keepNext: o.keepNext || false, indent: o.girinti });
const basliklar = [];   // icindekiler icin: [duzey, baslik]
const H1 = (t, icindekiler = true) => { if (icindekiler) basliklar.push([1, t]); return new Paragraph({ heading: HeadingLevel.HEADING_1, children: [new TextRun(t)] }); };
const H2 = t => { basliklar.push([2, t]); return new Paragraph({ heading: HeadingLevel.HEADING_2, children: [new TextRun(t)] }); };
const M = (metin, seviye = 0) => new Paragraph({ children: kosu(metin), numbering: { reference: 'madde', level: seviye },
  alignment: AlignmentType.JUSTIFIED, spacing: { after: 40 } });
const N = (metin, ref = 'sira') => new Paragraph({ children: kosu(metin), numbering: { reference: ref, level: 0 },
  alignment: AlignmentType.JUSTIFIED, spacing: { after: 50 } });
const BOS = (sonra = 0) => new Paragraph({ children: [], spacing: { after: sonra } });
const SAYFA = () => new Paragraph({ children: [new PageBreak()] });

function pngBoyut(dosya) {
  const b = fs.readFileSync(dosya);
  return { w: b.readUInt32BE(16), h: b.readUInt32BE(20), veri: b };
}
let sekilNo = 0, tabloNo = 0;
function resim(dosya, genCm) {
  const { w, h, veri } = pngBoyut(path.join(DIY, dosya));
  const gw = genCm * PX_CM;
  return new ImageRun({ type: 'png', data: veri, transformation: { width: Math.round(gw), height: Math.round(gw * h / w) } });
}
function sekil(dosya, genCm, yazi) {
  sekilNo++;
  return [
    new Paragraph({ children: [resim(dosya, genCm)], alignment: AlignmentType.CENTER, spacing: { before: 80, after: 40, line: 240, lineRule: LineRuleType.AUTO }, keepNext: true }),
    new Paragraph({ children: kosu(`**Şekil ${sekilNo}.** ${yazi}`, { size: 20 }), alignment: AlignmentType.CENTER, spacing: { after: 160 } }),
  ];
}
function yerTutucu(yazi) {
  sekilNo++;
  return [
    new Paragraph({ children: [new TextRun({ text: `[ ${yazi} — EKLENECEK ]`, bold: true, highlight: 'yellow', size: 22 })],
      alignment: AlignmentType.CENTER, spacing: { before: 200, after: 40 },
      border: { top: { style: BorderStyle.DASHED, size: 6, color: '999999', space: 12 }, bottom: { style: BorderStyle.DASHED, size: 6, color: '999999', space: 12 },
        left: { style: BorderStyle.DASHED, size: 6, color: '999999', space: 12 }, right: { style: BorderStyle.DASHED, size: 6, color: '999999', space: 12 } } }),
    new Paragraph({ children: kosu(`**Şekil ${sekilNo}.** ${yazi}`, { size: 20 }), alignment: AlignmentType.CENTER, spacing: { before: 120, after: 160 } }),
  ];
}
const kenar = { style: BorderStyle.SINGLE, size: 4, color: '8A99A8' };
const kenarlar = { top: kenar, bottom: kenar, left: kenar, right: kenar };
function hucre(metin, gen, o = {}) {
  return new TableCell({
    width: { size: gen, type: WidthType.DXA }, borders: kenarlar, verticalAlign: VerticalAlign.CENTER,
    shading: o.baslik ? { fill: 'DCE6F1', type: ShadingType.CLEAR, color: 'auto' } : (o.renk ? { fill: o.renk, type: ShadingType.CLEAR, color: 'auto' } : undefined),
    margins: { top: 40, bottom: 40, left: 80, right: 80 },
    children: String(metin).split('\n').map(s => new Paragraph({ children: kosu(s, { size: 19, ...((o.baslik || o.kalin) ? { bold: true } : {}) }),
      alignment: o.hiza || AlignmentType.LEFT, spacing: { after: 0 } })),
  });
}
function tablo(yazi, basliklar, satirlar, genCm, o = {}) {
  tabloNo++;
  const gen = genCm.map(c => Math.round(c * CM));
  const top = gen.reduce((a, b) => a + b, 0);
  const sat = [new TableRow({ tableHeader: true, children: basliklar.map((b, i) => hucre(b, gen[i], { baslik: true })) })];
  satirlar.forEach((r, ri) => sat.push(new TableRow({ cantSplit: true, children: r.map((c, i) => hucre(c, gen[i], {
    hiza: (o.sagHiza || []).includes(i) ? AlignmentType.RIGHT : AlignmentType.LEFT,
    kalin: o.sonKalin && ri === satirlar.length - 1,
    renk: o.sonKalin && ri === satirlar.length - 1 ? 'F2F2F2' : (o.ilkVurgu && ri === 0 ? 'FDE9E7' : undefined) })) })));
  return [
    new Paragraph({ children: kosu(`**Tablo ${tabloNo}.** ${yazi}`, { size: 20 }), alignment: AlignmentType.CENTER, spacing: { before: 120, after: 60 }, keepNext: true }),
    new Table({ width: { size: top, type: WidthType.DXA }, columnWidths: gen, alignment: AlignmentType.CENTER, rows: sat }),
    BOS(140),
  ];
}
const KOD = satirlar => satirlar.map((s, i) => new Paragraph({
  children: [new TextRun({ text: s.length ? s : ' ', font: 'Courier New', size: 17 })],
  shading: { fill: 'F3F5F8', type: ShadingType.CLEAR, color: 'auto' }, spacing: { after: 0, line: 240, lineRule: LineRuleType.AUTO },
  indent: { left: 340, right: 340 }, keepNext: i < satirlar.length - 1 }));

// ---------- kapak ----------
const kapak = [
  BOS(600),
  P('**T.C.**', { hiza: AlignmentType.CENTER, run: { size: 28 }, sonra: 60 }),
  P('**SAKARYA ÜNİVERSİTESİ**', { hiza: AlignmentType.CENTER, run: { size: 28 }, sonra: 60 }),
  P('BİLGİSAYAR VE BİLİŞİM BİLİMLERİ FAKÜLTESİ', { hiza: AlignmentType.CENTER, run: { size: 24 }, sonra: 900 }),
  P('**NESNELERİN İNTERNETİ VE UYGULAMALARI**', { hiza: AlignmentType.CENTER, run: { size: 26 }, sonra: 60 }),
  P('Dönem Projesi Raporu', { hiza: AlignmentType.CENTER, run: { size: 24 }, sonra: 900 }),
  P('**NodeMCU (ESP8266) ve MPU6050 ile**', { hiza: AlignmentType.CENTER, run: { size: 36 }, sonra: 60 }),
  P('**IoT Tabanlı Deprem (Sarsıntı) Dedektörü**', { hiza: AlignmentType.CENTER, run: { size: 36 }, sonra: 200 }),
  P('Sesli ve ışıklı alarm · canlı web arayüzü · Telegram bildirimi ve uzaktan kontrol', { hiza: AlignmentType.CENTER, run: { size: 22, italics: true }, sonra: 1400 }),
  P('**Hazırlayanlar**', { hiza: AlignmentType.CENTER, run: { size: 24 }, sonra: 60 }),
  P('Ayman Shabika – B231210581', { hiza: AlignmentType.CENTER, run: { size: 24 }, sonra: 40 }),
  P('Adem Batur – B241210051', { hiza: AlignmentType.CENTER, run: { size: 24 }, sonra: 200 }),
  P('**Ders sorumlusu:** Doç. Dr. Murat İSKEFİYELİ', { hiza: AlignmentType.CENTER, run: { size: 24 }, sonra: 600 }),
  P('Aralık 2026', { hiza: AlignmentType.CENTER, run: { size: 24 } }),
];

// ---------- govde ----------
const govde = [
  H1('Özet', false),
  P('Bu projede, deprem riski yüksek bölgelerde ev ve küçük binalarda kullanılabilecek düşük maliyetli bir IoT sarsıntı dedektörü tasarlanmış ve gerçeklenmiştir. Sistem, NodeMCU v3 (ESP8266) geliştirme kartı ile MPU6050 ivme ve jiroskop sensöründen oluşur. Sensör saniyede 100 kez okunur; titreşim, yer çekimi bileşeninden arındırılarak bir eşik ve süre puanı yöntemiyle değerlendirilir. Yaklaşık 0,2 saniye süren bir sarsıntıda buzzer ve LED ile alarm verilir, sarsıntı bittiğinde süre, en yüksek ivme (PGA), tahmini Mercalli şiddeti (MMI), yön ve frekans içeren bir olay kaydı oluşturulur. Kart kendi WiFi ağını açarak internet olmadan da canlı grafik sunan bir web arayüzü yayınlar; ev ağına bağlandığında ise Telegram Bot API üzerinden telefona bildirim gönderir ve /durum, /sustur, /test, /sim komutlarıyla internet üzerinden kontrol edilir [[(gerçek botla uçtan uca test: eklenecek)]]. Parça maliyeti yaklaşık 656 TL’dir. Raporda donanım ve yazılım tasarımı UML diyagramlarıyla açıklanmış, test sonuçları, maliyet analizi, bir iş modeli kanvası ve büyük veri altyapısı önerisi sunulmuştur.'),
  P('**Anahtar kelimeler:** Nesnelerin interneti, ESP8266, MPU6050, sarsıntı algılama, Telegram botu, büyük veri.', { sonra: 200 }),
  'ICINDEKILER',

  H1('1. Giriş'),
  P('Türkiye, nüfusunun büyük bölümü deprem tehlikesi yüksek bölgelerde yaşayan bir ülkedir. Deprem anında özellikle gece uyuyan, yaşlı, işitme güçlüğü olan ya da evde yalnız bulunan kişiler sarsıntıyı geç fark edebilir; uzakta yaşayan yakınları da ilk dakikalarda “evde ne oldu?” sorusuna cevap bulamaz. Bu projenin amacı, bulunduğu noktadaki güçlü sarsıntıyı yerinde algılayan, anında sesli ve ışıklı uyarı veren ve internet üzerinden bildirim gönderen, kurulumu kolay ve ucuz bir cihaz geliştirmektir.'),
  P('Dersin tanımına göre bir IoT nesnesi algılama, haberleşme, adreslenebilme ve veri işleme yeteneklerine sahiptir. Geliştirilen cihaz MPU6050 ile **algılar**, sarsıntıyı kart üzerinde **işler** (uç işleme), WiFi üzerinden IP adresi ve deprem.local adıyla **adreslenir**, web arayüzü ve Telegram ile **haberleşir**.'),
  P('Düşük maliyetli MEMS ivmeölçerlerle sarsıntı ölçen vatandaş bilimi ağları literatürde örnekleriyle bilinmektedir: Quake-Catcher Network bilgisayarlara takılan ucuz sensörlerle [4], MyShake ise akıllı telefonların ivmeölçerleriyle [5] deprem verisi toplamıştır. Profesyonel erken uyarı sistemleri, merkez üssüne yakın istasyonların algıladığı sarsıntıyı uzak bölgelere saniyeler önce bildirir [2], [3]. Bu proje bir deprem **tahmini** ya da resmî erken uyarı sistemi değildir; masa sallanarak gösterilebilen, bulunduğu yerdeki güçlü sarsıntıyı algılayan bir dedektördür. Bölüm 8’de ise bu tür cihazlar çok sayıda olduğunda elde edilecek verinin nasıl değerlendirilebileceği tartışılmıştır.'),

  H1('2. Sistem Tasarımı'),
  H2('2.1 Gereksinimler'),
  ...tablo('İşlevsel ve işlevsel olmayan gereksinimler', ['No', 'Gereksinim'], [
    ['F1', 'Sarsıntıyı 100 Hz örnekleme ile sürekli izlemek.'],
    ['F2', 'Sarsıntı yaklaşık 0,2 sn sürdüğünde sesli ve ışıklı alarm vermek; tek bir darbede (kapı çarpması) alarm vermemek.'],
    ['F3', 'Sarsıntı bitince sesi kesmek, uyarı ışığını ayarlanan süre boyunca yakmak (artçı uyarısı).'],
    ['F4', 'Her olayı kaydetmek: süre, en yüksek ivme (PGA), tahmini şiddet (MMI), yön ve baskın frekans.'],
    ['F5', 'Canlı grafik, ayarlar ve olay günlüğünü web tarayıcısında sunmak; internet olmadan da çalışmak.'],
    ['F6', 'İnternet üzerinden Telegram bildirimi göndermek ve uzaktan komut almak (/durum, /gecmis, /grafik, /sustur, /test, /sim); sarsıntı raporunu tablo ve grafik olarak göndermek.'],
    ['F7', 'Eşik, ses, ışık süresi, WiFi ve bot anahtarını elektrik kesilse de saklamak (EEPROM).'],
    ['NF', 'Parça maliyeti 700 TL’nin altında; uygulama kurmadan tarayıcıyla kullanılabilir; USB 5 V ile çalışır; bot anahtarı kodda değil cihazda saklanır.'],
  ], [1.4, 14.6]),
  H2('2.2 Sistem mimarisi'),
  P('Şekil 1’de sistemin katmanları görülmektedir. **Algılama katmanında** MPU6050 sensörü I²C ile karta bağlıdır. **Uç işleme katmanında** ESP8266 üzerinde çalışan gömülü yazılım sensörü okur, sarsıntıya karar verir, alarm çıkışlarını sürer ve olayları kaydeder. **Yerel erişim katmanında** kart aynı anda hem kendi “Deprem” WiFi ağını (erişim noktası) yayınlar hem de isteğe bağlı olarak ev ağına bağlanır; bilgisayar USB kabloyla da bağlanabilir. **İnternet katmanında** Telegram Bot API ile bildirim ve komut alışverişi yapılır, NTP sunucusundan gerçek saat alınır.'),
  ...sekil('2_sistem_mimarisi.png', 16, 'Sistem mimarisi: donanım, kart üzerindeki yazılım bileşenleri ve erişim yolları.'),
  H2('2.3 Kullanım durumu diyagramı'),
  P('Sistemin aktörleri evdeki kullanıcı, Telegram üzerinden uzaktan erişen kullanıcı ve sarsıntıyı ileten MPU6050 sensörüdür (Şekil 2). “Sarsıntıyı algıla” kullanım durumu her zaman alarmı içerir; Telegram bildirimi ise yalnızca bot bağlıysa devreye giren bir genişlemedir. UML gösterimleri için [16] esas alınmıştır.'),
  ...sekil('1_kullanim_durumu.png', 11, 'UML kullanım durumu diyagramı.'),

  H1('3. Donanım Tasarımı'),
  H2('3.1 Kullanılan bileşenler'),
  ...tablo('Donanım bileşenleri ve görevleri', ['Bileşen', 'Görevi', 'Açıklama'], [
    ['NodeMCU v3 (ESP8266, CH340)', 'Ana denetleyici, WiFi, web sunucu', '160 MHz, 4 MB flash, 3,3 V mantık [15]'],
    ['MPU6050 (GY-521)', '3 eksen ivme + 3 eksen jiroskop', 'I²C adres 0x68; ±8 g aralığı ve 21 Hz alçak geçiren filtre seçildi [14]'],
    ['Aktif buzzer', 'Sesli alarm', '5 V ile çalışır; transistörle sürülür'],
    ['2N2222 NPN transistör + 1 kΩ', 'Buzzer anahtarı', 'ESP8266 pininin akımı sınırlı olduğu için'],
    ['Kırmızı LED + 220 Ω', 'Alarm ve uyarı ışığı', 'Deprem sırasında hızlı, sonrasında yavaş yanıp söner'],
    ['Yeşil LED + 220 Ω', 'Normal durum (isteğe bağlı)', 'Kodda D7 pini ayrılmıştır'],
    ['Push buton', 'Sustur / kalibre', 'Kısa basış susturur, 2 sn basılı tutmak kalibre eder'],
    ['Breadboard, jumper, micro-USB kablo', 'Bağlantı ve güç', 'Kart USB’den 5 V alır'],
  ], [4.4, 4.6, 7.0]),
  H2('3.2 Devre şeması ve bağlantılar'),
  P('Devre şeması Şekil 3’te, breadboard üzerindeki kablolama görünümü Şekil 4’te verilmiştir. Çizimler bu rapor için vektörel (SVG) olarak hazırlanmıştır. MPU6050 kartın 3,3 V çıkışından beslenir. Aktif buzzer 5 V ile çalıştığından (kartın VU pini, USB’den gelen 5 V’u verir) ve ESP8266 pinleri 3,3 V ile düşük akım verebildiğinden buzzer 2N2222 transistörü ile anahtarlanır; 1 kΩ taban direnci pin akımını sınırlar. Buzzer ucu PWM ile sürüldüğü için ses seviyesi ve farklı alarm sesleri yazılımla ayarlanabilir. Buton, kartın dahili pull-up direnci kullanılarak D3 ile toprak arasına bağlanmıştır.'),
  ...sekil('3_devre_semasi.png', 15, 'Devre şeması.'),
  ...sekil('4_breadboard.png', 14.5, 'Breadboard kablolama görünümü (Fritzing tarzı çizim).'),
  ...tablo('NodeMCU pin bağlantıları', ['NodeMCU pini', 'Bağlandığı yer', 'Görev'], [
    ['3V3', 'MPU6050 VCC', 'Sensör beslemesi'],
    ['GND', 'MPU6050 GND, transistör emiteri, LED katotları, buton', 'Ortak toprak'],
    ['D1 (GPIO5)', 'MPU6050 SCL', 'I²C saat'],
    ['D2 (GPIO4)', 'MPU6050 SDA', 'I²C veri'],
    ['D3 (GPIO0)', 'Buton → GND', 'Giriş, dahili pull-up (açılışta basılı tutulmamalı)'],
    ['D5 (GPIO14)', 'R1 1 kΩ → Q1 tabanı', 'Buzzer (PWM)'],
    ['D6 (GPIO12)', 'R2 220 Ω → kırmızı LED', 'Alarm ışığı'],
    ['D7 (GPIO13)', 'R3 220 Ω → yeşil LED', 'İsteğe bağlı'],
    ['VU (5 V, USB)', 'Buzzer (+)', 'Buzzer beslemesi'],
  ], [3.2, 7.6, 5.2]),

  H1('4. Yazılım Tasarımı ve Gerçekleme'),
  H2('4.1 Geliştirme ortamı'),
  P('Gömülü yazılım Arduino IDE 2.3 (arduino-cli) ve ESP8266 Arduino çekirdeği 3.1.2 ile C++ dilinde yazılmıştır. Yalnızca çekirdekle gelen kütüphaneler kullanılmıştır: Wire (I²C), EEPROM, ESP8266WiFi, ESP8266WebServer, DNSServer, ESP8266mDNS, WiFiClientSecure (BearSSL) ve ESP8266HTTPClient. Kaynak kod yaklaşık 1380 satırdır; web arayüzü (HTML, CSS ve JavaScript, yaklaşık 44 KB) programın içine gömülüdür. Derlenen program flash belleğin yaklaşık 499 KB’ını, değişkenler 80 KB RAM’in yaklaşık 36 KB’ını kullanır. TLS el sıkışmasını hızlandırmak için işlemci 160 MHz’de çalıştırılmıştır. Ana döngüde bekleme (delay) kullanılmaz: her 10 ms’de sensör okunur, ardından buton, çıkışlar, seri komutlar, web sunucu ve Telegram istemcisi sırayla işlenir. Tek istisna, birkaç saniye sürebilen Telegram HTTPS istekleridir (Bölüm 4.5).'),
  H2('4.2 Sarsıntı algılama algoritması'),
  P('Algoritmanın akışı Şekil 5’teki UML aktivite diyagramında verilmiştir. Temel adımlar şunlardır:'),
  N('**Hatalı okumaların ayıklanması:** Testlerde buzzer çalarken oluşan elektriksel parazitin I²C okumalarını bozduğu ve alarmın kendi kendini sürdürdüğü görülmüştür. Bu nedenle tamamı sıfır olan, sıcaklığı bir anda 4 °C’den fazla sıçrayan okumalar atılır; arka arkaya 20 hatalı okumada sensör yeniden ayarlanır. Tek örnekli sivrilikler 3 örneklik ortanca (medyan) filtresiyle temizlenir.'),
  N('**Yer çekiminin çıkarılması:** Sakin durumdaki ivme vektörü b yavaşça öğrenilir; anlık sapma d = a − b hesaplanır. Böylece cihaz eğik dursa bile yalnızca titreşim ölçülür.'),
  N('**Titreşim şiddeti:** |d| değeri üstel ortalama ile yumuşatılır: titreşim = 0,85·titreşim + 0,15·|d|.'),
  N('**Süre puanı:** Titreşim eşiği (varsayılan 0,02 g) aştığı her örnekte puan 10 artar, aşmadığında 5 azalır. Puan 200’e ulaşınca (yaklaşık 0,2 sn net sarsıntı) alarm başlar. Böylece tek bir darbe alarm vermez, sarsıntı arasındaki kısa sessizlikler de alarmı kesmez.'),
  N('**Sarsıntının bitişi:** 0,5 sn boyunca eşik aşılmazsa ses kesilir ve olay raporu hazırlanır.'),
  P('Olay raporundaki büyüklükler kart üzerinde hesaplanır. Yön, yatay ivmelerin kovaryans matrisinin ana ekseninden θ = ½·atan2(2Sxy, Sxx − Syy) ile; baskın frekans, en çok sallanan eksenin sıfır geçişlerinden bulunur. Tahmini şiddet, en yüksek ivmeden (PGA, cm/s²) Wald ve arkadaşlarının [1] ilişkisiyle hesaplanır: MMI = 3,66·log₁₀(PGA) − 1,66; MMI < 5 için MMI = 2,20·log₁₀(PGA) + 1,0. Yazılım ayrıca cihazın 15°’den fazla eğilmesini ve serbest düşüşünü (toplam ivme < 0,4 g) ayrı olay olarak kaydeder. Algoritmanın çekirdeği aşağıda verilmiştir:'),
  ...KOD([
    'float dx = ax - bx, dy = ay - by, dz = az - bz;   // yer cekimi cikarildi',
    'titresim = titresim * 0.85f + sqrtf(dx*dx + dy*dy + dz*dz) * 0.15f;',
    'if (titresim > esik) { puan = min(puan + 10, 1000); sonSarsinti = simdi; }',
    'else                 { puan = max(puan - 5, 0); }',
    'if (!alarm && puan >= TETIK_PUAN) {                 // TETIK_PUAN = 200',
    '  alarm = true; olayKaydet(5, ...);                 // deprem basladi',
    '}',
    'if (alarm && simdi - sonSarsinti > SES_BIRAKMA_MS) { // 500 ms',
    '  alarm = false; uyari = true; olayKaydet(0, ...);  // sure, PGA, yon, frekans',
    '}',
  ]),
  BOS(120),
  ...sekil('7_aktivite_diyagrami.png', 7.6, 'UML aktivite diyagramı: sarsıntı algılama algoritması.'),
  H2('4.3 Durum makinesi'),
  P('Cihazın davranışı Şekil 6’daki durum makinesiyle tanımlanır: açılışta 2 saniyelik kalibrasyondan sonra SAKİN durumuna geçilir. Sarsıntıda DEPREM durumunda siren ve hızlı yanıp sönen LED çalışır; alarm buton, web arayüzü ya da Telegram /sustur komutuyla susturulabilir. Sarsıntı bitince SARSINTI DURDU durumunda ses kesilir, LED ayarlanan süre (varsayılan 30 sn; 10–600 sn arası ayarlanabilir) artçı uyarısı olarak yanıp söner; yeni bir sarsıntı yeniden alarmı başlatır. Her geçiş olay günlüğüne yazılır.'),
  ...sekil('5_durum_diyagrami.png', 12, 'UML durum diyagramı.'),
  H2('4.4 Web arayüzü ve yerel erişim'),
  P('Kart, gömülü web sunucusu üzerinden Şekil 7’deki arayüzü yayınlar. Arayüz canlı titreşim grafiği, 3 eksen ivme grafiği, sarsıntı yönü pusulası, sensör durumu, ayarlar ve olay günlüğünü gösterir; olay günlüğü CSV olarak indirilebilir. Tarayıcı, Tablo 4’teki JSON uçlarını düzenli olarak sorgular. Arayüze üç yoldan erişilir:'),
  M('**“Deprem” WiFi ağı:** Kart her zaman şifresiz bir erişim noktası açar. Çalışan DNS sunucusu her adı kartın adresine (192.168.4.1) yönlendirdiği için telefon ya da bilgisayar bu ağa bağlanınca sayfa otel WiFi’lerindeki gibi kendiliğinden açılır (captive portal).'),
  M('**Ev/okul WiFi’si:** Sayfadan bir ağ seçilirse kart o ağa da bağlanır (AP ve istasyon aynı anda). mDNS [19] sayesinde aynı ağdaki bilgisayarlar http://deprem.local adresiyle cihaza ulaşır; Telegram için gereken internet de bu bağlantıdan sağlanır.'),
  M('**USB kablo:** Bilgisayarda Chrome/Edge ile açılan aynı sayfa, Web Serial API [18] ile seri porttan gelen veriyi okur ve komutları seri porttan gönderir. Böylece bilgisayarın kendi internet bağlantısı kesilmeden cihaz izlenebilir.'),
  ...sekil('10_web_arayuzu.png', 10.5, 'Web arayüzü, örnek verilerle (sarsıntı bitmiş, uyarı ışığı yanıyor; bu görüntüde WiFi ve Telegram bağlı değil).'),
  ...tablo('Web sunucusunun JSON/HTTP uçları', ['Uç', 'Görevi'], [
    ['/', 'Web arayüzü (HTML + JavaScript, programa gömülü)'],
    ['/veri?son=n', 'n numaralı örnekten sonraki titreşim ve x, y, z ivmeleri ile anlık durum'],
    ['/durum, /olaylar?son=n', 'Sensör ve sistem durumu; olay günlüğü'],
    ['/ayar?esik=&ses=&sure=&seviye=', 'Eşik, alarm sesi, uyarı ışığı süresi ve ses seviyesini değiştirir (EEPROM’a yazılır)'],
    ['/sustur, /kalibre, /test, /sim?sn=', 'Alarmı susturur, kalibre eder, sesi dener, deprem simülasyonu başlatır'],
    ['/tara, /wifi', 'WiFi ağlarını tarar; seçilen ağı ve şifresini kaydeder'],
    ['/telegram', 'Telegram bot anahtarını kaydeder (boş gönderilirse siler)'],
  ], [5.6, 10.4]),
  H2('4.5 Telegram ile internet üzerinden kontrol'),
  P('Cihazın internet üzerinden kontrolü, Telegram Bot API [17] ile sağlanır. Kullanıcı Telegram’da @BotFather ile bir bot oluşturur ve verdiği anahtarı web arayüzüne girer; anahtar kodda değil cihazın EEPROM belleğinde durur. Kart, api.telegram.org adresine doğrudan HTTPS (BearSSL) ile bağlanır: getMe ile anahtarı doğrular, getUpdates ile gelen mesajları birkaç saniyede bir yoklar, sendMessage ile mesaj gönderir. Bota ilk /start yazan kişi cihazın sahibi olarak kaydedilir; başka kişilerden gelen komutlar yok sayılır. Bildirimler bir kuyruğa konur ve döngüde sırayla gönderilir. Her HTTPS isteği eşzamanlıdır (en fazla 5 sn, resim gönderirken 12 sn zaman aşımı); bu sırada sensör okumasının ve alarm sesinin ne kadar etkilendiği gerçek bot testinde ölçülecektir. Bağlantı hatasında bekleme süresi 10 sn’den 80 sn’ye kadar artırılır. Deprem anındaki mesaj akışı Şekil 8’deki sıralama diyagramında gösterilmiştir. Sarsıntı bitince rapor, Telegram’ın HTML biçimiyle hizalı bir tablo olarak gönderilir; ardından sarsıntının titreşim grafiği resim olarak gelir (sendPhoto). Kart her 100 ms’nin en yüksek titreşimini son 15 saniye için bellekte tutar ve grafiğe bunları koyar.'),
  ...sekil('6_siralama_diyagrami.png', 14.5, 'UML sıralama diyagramı: sarsıntının algılanması, Telegram bildirimi ve uzaktan susturma.'),
  ...tablo('Telegram komutları ve otomatik mesajlar', ['Komut / olay', 'Cihazın yanıtı'], [
    ['/start', 'İlk yazan kişiyi sahip olarak kaydeder, komut listesini gönderir'],
    ['/durum', 'Durum tablosu: anlık titreşim, eşik, sensör sıcaklığı, çalışma süresi ve yerel adres'],
    ['/gecmis', 'Son 8 sarsıntı tablosu: no, saat, süre, en yüksek ivme, MMI'],
    ['/grafik', 'Son 15 saniyenin titreşim grafiği (resim)'],
    ['/sustur', 'Çalan alarmı susturur ya da uyarı ışığını kapatır'],
    ['/test, /sim', 'Sesi dener; 8 saniyelik deprem simülasyonu başlatır'],
    ['Deprem başladı (otomatik)', '“DEPREM ALGILANDI!”, başlangıç ivmesi ve saat'],
    ['Sarsıntı durdu (otomatik)', 'Rapor tablosu (süre, en yüksek ivme, MMI, yön, frekans, dikey pay, saat) ve sarsıntının titreşim grafiği'],
  ], [4.6, 11.4]),
  ...yerTutucu('Telegram sohbetinin ekran görüntüsü (deprem bildirimi ve /durum yanıtı)'),
  H2('4.6 Derste gösterilenin dışında kullanılan platformlar'),
  P('Derste NodeMCU ve Arduino IDE, Blynk/Arduino Cloud, App Inventor 2, NFC, Firebase, ThingSpeak, Postman ve Adafruit MQTT uygulamaları gösterilmiştir. Bu projede bunlara ek olarak kullanılan platformlar ve özellikleri Tablo 6’da verilmiştir.'),
  ...tablo('Derste gösterilenin dışında kullanılan platformlar', ['Platform', 'Amaç', 'Kullanılan özellikler'], [
    ['**Telegram Bot API**', 'İnternet üzerinden bildirim ve kontrol', 'getMe, getUpdates, sendMessage ve sendPhoto; HTML biçimli tablolar; sahip kaydı. Ek kütüphane ya da aracı sunucu olmadan, ESP8266 üzerinde doğrudan TLS istemcisiyle.'],
    ['**QuickChart**', 'Sarsıntı grafiği', 'Grafik kartta çizilmez; kart son saniyelerin ölçümlerini bir QuickChart adresine yazar, Telegram resmi bu adresten kendisi indirir. Kartın sınırlı belleği yorulmaz.'],
    ['**Web Serial API**', 'USB kabloyla web arayüzü', 'Aynı arayüz Chrome/Edge’de seri porttan çalışır; bilgisayarın kendi internet bağlantısı kesilmez.'],
    ['**DNS sunucusu (captive portal) ve mDNS**', 'Uygulama kurmadan erişim', '“Deprem” ağına bağlanınca sayfa kendiliğinden açılır; ev ağında deprem.local adıyla erişilir.'],
    ['**ESP8266 web sunucusu**', 'Yerel arayüz ve API', 'Aynı anda erişim noktası ve istasyon modu, JSON tabanlı API, tarayıcıda çizilen canlı grafikler, EEPROM’da kalıcı ayarlar, NTP ile gerçek saat.'],
  ], [3.6, 3.6, 8.8]),

  H1('5. Geliştirme Süreci ve Testler'),
  H2('5.1 Geliştirme adımları'),
  P('Sistem tek seferde değil, her aşaması ayrı ayrı denenerek kurulmuştur:'),
  N('**Parça seçimi:** Gerekli parçalar elimizdeki eğitim kitlerinden seçildi; proje için yeni parça alınmadı.', 'sira3'),
  N('**Devre kurulumu:** MPU6050, LED’ler, buton ve transistörlü buzzer devresi breadboard üzerinde adım adım kuruldu.', 'sira3'),
  N('**Algılama algoritması:** Sensör ölçümleri seri port üzerinden bilgisayarda canlı grafikle izlendi; durgun gürültü ölçülerek eşik ve süre puanı belirlendi.', 'sira3'),
  N('**Web arayüzü:** Önce kartın kendi “Deprem” WiFi ağı ve captive portal yapıldı; ardından USB kabloyla çalışan Web Serial sürümü ve ev ağına bağlanma (deprem.local) eklendi.', 'sira3'),
  N('**Telegram:** Bildirim ve uzaktan komutlar eklendi; sarsıntı raporunun tablo ve grafik olarak gönderilmesi en son eklendi.', 'sira3'),
  N('**Test ve belgeleme:** Bölüm 5.3’teki testler yapıldı; UML diyagramları PlantUML ile, devre çizimleri SVG olarak hazırlandı.', 'sira3'),
  H2('5.2 Karşılaşılan sorunlar ve çözümler'),
  P('Gerçekleme sırasında karşılaşılan başlıca sorunlar ve çözümleri Tablo 7’de verilmiştir.', { keepNext: true }),
  ...tablo('Karşılaşılan sorunlar ve çözümleri', ['Sorun', 'Nedeni', 'Çözüm'], [
    ['Alarm, sarsıntı bittikten sonra birkaç saniye daha sürüyordu', 'Buzzer öterken oluşan elektriksel parazit I²C okumalarını bozuyordu; bozuk değerler sarsıntı sanıldığı için alarm kendi sesiyle sürüyordu.', 'Bozuk okumalar ayıklandı ve 3 örneklik ortanca filtresi eklendi (Bölüm 4.2). Ses artık sarsıntı bitince yaklaşık 0,8 sn’de kesiliyor.'],
    ['Bilgisayar “Deprem” ağına bağlanınca interneti kesiliyordu', 'Kartın erişim noktasında internet yoktur; bilgisayar aynı anda tek WiFi ağına bağlanabildiği için kendi ağından kopuyordu.', 'Arayüzün USB kabloyla çalışan Web Serial sürümü yapıldı; kart ayrıca ev ağına bağlanabilir hâle getirildi (deprem.local).'],
    ['NodeMCU breadboard’a takılınca 5 V pinine ulaşılamıyordu', 'Kart geniş olduğu için breadboard’a yalnızca bir kenarından takılabildi; buzzer için gereken 5 V’u veren VU pini boşta kalan kenardaydı.', 'Kart, kullanılan D pinleri breadboard’a gelecek şekilde takıldı; VU pinine ayrı bir tel bağlanarak 5 V güç hattına alındı.'],
  ], [4.0, 6.0, 6.0]),
  H2('5.3 Test sonuçları'),
  P('Testler, cihaz masa üzerindeyken USB seri port üzerinden ölçüm alınarak ve kartın yerleşik deprem simülasyonu (X ekseninde 3 Hz, Y ekseninde 2 Hz, genliği artan salınım) kullanılarak yapılmıştır. Sonuçlar Tablo 8’de özetlenmiştir.'),
  ...tablo('Test sonuçları', ['Test', 'Yöntem', 'Sonuç'], [
    ['Durgun gürültü', 'Cihaz hareketsizken 3 sn ölçüm', 'Titreşim en fazla 0,0025 g (eşik 0,02 g); yanlış alarm yok'],
    ['Buzzer paraziti', 'Buzzer %100 seste çalarken ölçüm', 'Düzeltme öncesi bozuk I²C okumaları alarmı kendiliğinden sürdürüyordu; ayıklama ve ortanca filtre sonrası titreşim en fazla 0,0031 g, alarm tetiklenmedi'],
    ['Alarm tetiklenmesi', 'Algoritma gereği', 'En az 0,2 sn net eşik üstü sarsıntı gerekir; tek darbe alarm vermez'],
    ['Sarsıntı bitişinin algılanması', 'Simülasyon bitişi ile “sarsıntı durdu” olayı arası', '0,78 sn ve 0,81 sn (iki deneme)'],
    ['Olay akışı', 'Simülasyonda olay günlüğü', '“Deprem başladı” → “Sarsıntı durdu” → “Uyarı bitti” doğru sırayla kaydedildi'],
    ['Captive portal', 'Bilgisayarın “Deprem” ağına bağlanması', 'IP 192.168.4.100 alındı; sayfa 0,2 sn’de yüklendi; Windows ve Android bağlantı denetim adresleri karta yönlendirildi; tüm alan adları 192.168.4.1’e çözüldü'],
    ['USB / Web Serial', 'Chrome’da kabloyla bağlantı', 'Canlı veri ve komutlar çalıştı'],
    ['Ev WiFi’si ve mDNS', 'Kartı ev ağına bağlayıp http://deprem.local adresini açma', '[[Gerçek ağda test: eklenecek]]'],
    ['Kalıcı ayarlar', 'Kartın yeniden programlanması', 'Eşik (0,02 g), ses (%45) ve ışık süresi (10 sn) korundu'],
    ['Telegram', 'Seri porttan anahtar girme ve silme', 'Durum geçişleri doğru (kapalı → internet bekleniyor → kapalı). [[Gerçek bot ile uçtan uca test: eklenecek]]'],
  ], [3.4, 5.0, 7.6]),
  P('Ölçümler, seçilen 0,02 g eşiğin masa ya da duvarın hafif sallanmasını yakalayacak kadar hassas, durgun gürültünün ise bu eşiğin yaklaşık sekizde biri olduğunu göstermektedir. Buzzer parazitinin bulunup giderilmesi, sensör verisinin doğrulanmadan kullanılmaması gerektiğini gösteren önemli bir deneyim olmuştur.'),
  ...yerTutucu('Cihazın maket/kutu içindeki fotoğrafı'),

  H1('6. Maliyet Analizi'),
  P('Projede kullanılan parçalar daha önce alınmış eğitim kitlerinden temin edildiği için proje için yeni harcama yapılmamıştır. Tablo 9’da, aynı parçaların piyasa maliyeti çevrimiçi bir elektronik satış sitesinin (Robotistan) 16.12.2026 tarihli liste fiyatlarıyla hesaplanmıştır.'),
  ...tablo('Maliyet analizi (Robotistan liste fiyatları, 16.12.2026)', ['No', 'Bileşen', 'Adet', 'Birim fiyat (TL)', 'Tutar (TL)'], [
    ['1', 'NodeMCU V3 ESP8266 ESP-12E (CH340)', '1', '226,73', '226,73'],
    ['2', 'MPU6050 6 eksen ivme ve jiroskop sensörü (GY-521)', '1', '211,11', '211,11'],
    ['3', 'Aktif buzzer modülü', '1', '27,48', '27,48'],
    ['4', '2N2222A transistör (TO-92)', '1', '7,00', '7,00'],
    ['5', '5 mm LED (kırmızı, yeşil)', '2', '0,87', '1,74'],
    ['6', '1/4 W direnç (1 kΩ, 2 × 220 Ω)', '3', '0,25', '0,75'],
    ['7', 'Push buton 6×6 mm', '1', '2,31', '2,31'],
    ['8', 'Breadboard 830 pin', '1', '64,21', '64,21'],
    ['9', 'Jumper kablo erkek-erkek (65’li paket)', '1', '74,95', '74,95'],
    ['10', 'Micro USB data kablosu', '1', '39,35', '39,35'],
    ['', 'Yazılım ve servisler (Arduino IDE, ESP8266 çekirdeği, Telegram Bot API, PlantUML)', '–', '0,00', '0,00'],
    ['', 'TOPLAM', '', '', '655,63'],
  ], [1.0, 8.4, 1.3, 2.7, 2.6], { sagHiza: [2, 3, 4], sonKalin: true }),
  P('Seri üretimde geliştirme kartı yerine doğrudan ESP modülü ve MEMS sensör içeren tek bir baskılı devre kartı kullanılarak, breadboard ve kablo masrafı da ortadan kalkacağı için birim maliyetin önemli ölçüde düşeceği öngörülmektedir. Elektrik tüketimi bir USB şarj adaptörüyle karşılanabilecek düzeydedir.'),
  H1('7. İş Fikri: SarsıntıBekçisi'),
  P('Projeden doğan iş fikri “SarsıntıBekçisi”, evler ve binalar için düşük maliyetli bir sarsıntı dedektörü ile bu cihazlardan toplanan veriye dayalı hizmetlerden oluşur. İş modeli Osterwalder ve Pigneur’un dokuz bloklu kanvasıyla [7] bir sonraki sayfada özetlenmiştir (Şekil 11). Gelir; cihaz satışı, aylık premium abonelik (aile grubu bildirimi, SMS veya arama ile uyarı, geçmiş raporlar), kurumlara çoklu cihaz yönetim paneli lisansı ve anonimleştirilmiş toplu veri raporlarından elde edilir.'),
];

// ---------- is modeli (yatay sayfa) ----------
const yatay = [
  ...sekil('8_is_modeli_kanvasi.png', 23.6, 'İş Modeli Kanvası [7] (hedef kitle kırmızı ile vurgulanmıştır).'),
];

const son = [
  H2('7.1 Hedef kitle'),
  P('İş modelinin merkezinde hedef kitle bulunmaktadır. Hedef kitle, ihtiyacın en yoğun olduğu gruptan başlayarak Tablo 10’daki gibi belirlenmiştir. Birincil hedef kitlenin iki temel ihtiyacı vardır: sarsıntıyı gece bile hemen fark etmek ve yakınının evinde ne olduğunu anında öğrenmek. Ürünün sesli alarmı ve Telegram bildirimi doğrudan bu ihtiyaçlara cevap verir; düşük fiyatı ve uygulama gerektirmeyen kurulumu bu grubun alım kararını kolaylaştırır.'),
  ...tablo('Hedef kitle (birincil hedef kitle vurgulanmıştır)', ['Hedef kitle', 'Kimler?', 'İhtiyacı / ürünün faydası'], [
    ['**1. Deprem riski yüksek illerdeki aileler (birincil)**', 'Evinde yaşlı, engelli ya da küçük çocuk bulunan aileler ve bu kişilerden uzakta yaşayan yakınları', 'Sarsıntıyı gece bile hemen fark etmek; yakınının evinde ne olduğunu telefondan anında öğrenmek'],
    ['**2. Apartman ve site yönetimleri**', 'Yöneticiler ve bina sakinleri', 'Her binaya bir dedektör; tüm binaları tek panelden izleme ve sakinlere toplu bildirim'],
    ['**3. Okullar, yurtlar ve hastaneler**', 'Kalabalık binaların yöneticileri', 'Sarsıntının herkesçe aynı anda fark edilmesi ve tahliyenin hızlanması'],
    ['**4. Küçük işletmeler ve atölyeler**', 'Makine, ocak ya da gaz kullanan iş yerleri', 'Röle ile makine, ocak ya da gaz vanasının sarsıntıda otomatik kapatılması'],
    ['**5. Veri müşterileri**', 'Sigorta şirketleri, belediyeler ve araştırmacılar', 'Anonim sarsıntı ve bina titreşimi raporları'],
  ], [4.6, 5.4, 6.0], { ilkVurgu: true }),
  P('__Örnek kullanıcı (birincil hedef kitle):__ İstanbul’da çalışan 38 yaşındaki bir kullanıcının annesi İzmit’te yalnız yaşamaktadır. Gece meydana gelen bir sarsıntıda annesinin evindeki cihaz alarm çalarak onu uyandırır; aynı anda kullanıcının telefonuna “Deprem algılandı” mesajı ve ardından şiddet raporu gelir. Kullanıcı /durum komutuyla cihazın çalıştığını teyit eder ve annesini hemen arar.'),
  H1('8. Büyük Veri: Elde Edilebilecek Bilgiler ve Altyapı'),
  P('Tek bir dedektör yalnızca bulunduğu noktayı ölçer. Ancak iş modelindeki gibi on binlerce cihaz her saniye veri gönderdiğinde ortaya çıkan veri, büyük verinin hacim, hız ve çeşitlilik özelliklerini taşır. Bu bölümde, deprem tahmini gibi bilimsel olarak mümkün olmayan iddialardan kaçınılarak, bu veriden hayatı kolaylaştıracak hangi bilgilerin çıkarılabileceği ve bunun için gereken altyapı açıklanmıştır.'),
  H2('8.1 Çıkarılabilecek anlamlı bilgiler'),
  N('**Mahalle ölçeğinde anlık sarsıntı haritası:** Deprem anında cihazların ölçtüğü en yüksek ivme ve tahmini şiddet [1] saniyeler içinde haritaya dökülür. Hangi mahallelerin daha şiddetli sarsıldığı ilk dakikalarda görülür; arama-kurtarma ve yardım ekipleri buna göre önceliklendirilir.', 'sira2'),
  N('**Bina sağlığı karnesi:** Cihazlar sakin zamanlarda da binanın ortam titreşimini kaydeder ve binanın doğal frekansı yıllar içinde izlenir. Büyük bir sarsıntıdan sonra doğal frekansta kalıcı düşüş, taşıyıcı sistemde hasar belirtisi olabilir [6]; bu binalar mühendis incelemesinde öne alınır.', 'sira2'),
  N('**Saniyeler önceden uyarı:** Merkez üssüne yakın cihazlar sarsıntıyı yakaladığında, sarsıntı dalgası henüz ulaşmamış bölgelerdeki kullanıcılara birkaç saniye önceden bildirim gönderilebilir [2], [5]. Bu bir tahmin değil, başlamış bir depremin hızlı duyurulmasıdır.', 'sira2'),
  N('**Yanlış alarmların ayıklanması:** Tek cihazdaki sarsıntı (kapı çarpması, çocuğun masayı sallaması) ile aynı anda yüzlerce cihazın sarsılması ayırt edilir. Bu “kalabalık doğrulaması” bildirimlerin güvenilirliğini artırır.', 'sira2'),
  N('**Zemin etkisi haritası:** Aynı depremde birbirine yakın bölgelerde ölçülen farklı şiddetler zeminin sarsıntıyı büyüttüğü yerleri gösterir. Bu bilgi kentsel dönüşüm önceliği ve sigorta risk analizi için kullanılabilir.', 'sira2'),
  H2('8.2 Veri hacmi'),
  P('100.000 cihazın her biri saniyede bir kez yaklaşık 100 baytlık bir özet (titreşim, PGA, frekans, durum) gönderirse sistem saniyede yaklaşık 10 MB, günde yaklaşık 864 GB, ayda yaklaşık 26 TB veri alır. Deprem anında olay bölgesindeki cihazlar 100 Hz ham veri (6 eksen × 2 bayt × 100 = 1,2 KB/sn) gönderdiğinde, 50.000 cihaz için birkaç saniye içinde yaklaşık 60 MB/sn’lik ani bir yük oluşur. Bu hacim ve ani yük, tek bir sunucu ve klasik veritabanı yerine ölçeklenebilir bir büyük veri altyapısı gerektirir.'),
  H2('8.3 Önerilen altyapı ve gerekçeleri'),
  P('Önerilen altyapı (Şekil 12), gerçek zamanlı bir hız katmanı ile geçmiş veriyi işleyen bir toplu işleme katmanını birleştiren Lambda mimarisine [8] dayanır. Her katmanda seçilen teknoloji ve gerekçesi Tablo 11’de verilmiştir; veri yoğun sistemlerin tasarım ilkeleri için [9] esas alınmıştır.'),
];

// sekil + tablo yan yana (buyuk veri)
sekilNo++;
const bvSekil = sekilNo;
const bvGen = [Math.round(6.4 * CM), Math.round(9.6 * CM)];
const bvYan = new Table({
  width: { size: bvGen[0] + bvGen[1], type: WidthType.DXA }, columnWidths: bvGen, alignment: AlignmentType.CENTER,
  borders: { top: { style: BorderStyle.NONE }, bottom: { style: BorderStyle.NONE }, left: { style: BorderStyle.NONE }, right: { style: BorderStyle.NONE },
    insideHorizontal: { style: BorderStyle.NONE }, insideVertical: { style: BorderStyle.NONE } },
  rows: [new TableRow({ cantSplit: true, children: [
    new TableCell({ width: { size: bvGen[0], type: WidthType.DXA }, borders: { top: { style: BorderStyle.NONE }, bottom: { style: BorderStyle.NONE }, left: { style: BorderStyle.NONE }, right: { style: BorderStyle.NONE } },
      verticalAlign: VerticalAlign.CENTER, children: [
        new Paragraph({ children: [resim('9_buyuk_veri_mimarisi.png', 6.1)], alignment: AlignmentType.CENTER, spacing: { after: 40, line: 240, lineRule: LineRuleType.AUTO } }),
        new Paragraph({ children: kosu(`**Şekil ${bvSekil}.** Önerilen büyük veri altyapısı.`, { size: 20 }), alignment: AlignmentType.CENTER, spacing: { after: 0 } }) ] }),
    new TableCell({ width: { size: bvGen[1], type: WidthType.DXA }, borders: { top: { style: BorderStyle.NONE }, bottom: { style: BorderStyle.NONE }, left: { style: BorderStyle.NONE }, right: { style: BorderStyle.NONE } },
      margins: { left: 200 }, verticalAlign: VerticalAlign.CENTER, children: [
        P('**Veri akışı:**', { sonra: 60 }),
        M('Cihaz, ham veriyi kendisi işleyip (uç işleme) saniyede bir özet gönderir; ham 100 Hz veriyi yalnızca olay sırasında yollar.'),
        M('Mesajlar MQTT ile alınır ve Kafka’da dayanıklı bir olay akışına yazılır.'),
        M('Flink, saniyelik pencerelerde bölge özetlerini çıkarır ve aynı anda çok cihaz tetiklendiğinde uyarı üretir.'),
        M('Güncel veri TimescaleDB’de, ham arşiv veri gölünde tutulur.'),
        M('Spark, arşiv üzerinde bina profilleri ve risk puanları üretip zaman serisi veritabanına yazar.'),
        M('Sonuçlar Grafana panoları, sarsıntı haritası, Telegram/SMS ve AFAD/belediye API’si ile sunulur.'),
      ] }),
  ] })],
});

const son2 = [
  bvYan, BOS(120),
  ...tablo('Büyük veri altyapısında seçilen teknolojiler ve gerekçeleri', ['Katman', 'Teknoloji', 'Gerekçe'], [
    ['Uç işleme', 'ESP8266 / ESP32 üzerinde özellik çıkarımı', 'Sürekli ham veri yerine 1 Hz özet gönderilir; mesaj sayısı 100 kat, veri miktarı yaklaşık 12 kat azalır.'],
    ['Veri toplama', 'MQTT (EMQX kümesi), TLS', 'Kısıtlı cihazlar için tasarlanmış hafif yayınla-abone ol protokolü; QoS seviyeleri ve bağlantısı kopan cihazı bildiren “son vasiyet” mesajı [13].'],
    ['Olay akışı', 'Apache Kafka', 'Bölümlenmiş, kopyalanan ve diske yazılan günlük; çok yüksek mesaj hızı; aynı veri hem gerçek zamanlı işleme hem arşive yeniden oynatılabilir biçimde verilir [10].'],
    ['Akış işleme', 'Apache Flink', 'Olay zamanına göre pencereleme, düşük gecikme ve durum yönetimi; “aynı bölgede çok sayıda cihaz aynı anda sarsıldı mı?” kararı saniyeler içinde verilir [12].'],
    ['Sıcak depolama', 'TimescaleDB + PostGIS', 'Zaman serisi sorguları SQL ile, bina ve mahalle konum sorguları PostGIS ile yapılır; panolar için hızlıdır.'],
    ['Soğuk depolama', 'MinIO / S3 + Parquet (veri gölü)', 'Ucuz nesne depolama ve sütunlu sıkıştırılmış biçim; yıllarca ham veri saklanabilir.'],
    ['Toplu analiz ve ML', 'Apache Spark (MLlib)', 'Terabaytlarca arşivde dağıtık işlem: bina doğal frekans eğilimi, anomali tespiti ve yanlış alarm sınıflandırma modelleri [11].'],
    ['Sunum', 'Grafana, web harita, Telegram/SMS, REST API', 'Gerçek zamanlı panolar, kullanıcı bildirimleri ve afet kurumlarıyla veri paylaşımı.'],
  ], [2.9, 4.4, 8.7]),
  P('**Gizlilik ve güvenlik:** Konum verisi kişisel veri sayıldığından (KVKK) cihazlardan yalnızca bina veya mahalle düzeyinde konum alınmalı, veriler açık rızayla toplanmalı, iletimde TLS ile şifrelenmeli ve toplu raporlarda anonimleştirilmelidir.'),

  H1('9. Sonuç ve Gelecek Çalışmalar'),
  P('Bu projede, yaklaşık 656 TL parça maliyetiyle sarsıntıyı yerinde algılayan, alarm veren, olay raporu üreten ve internet üzerinden bildirim gönderip komut alabilen bir IoT cihazı gerçeklenmiştir [[(Telegram ve ev ağı testleri: eklenecek)]]. Kart üzerindeki algoritma 0,02 g gibi küçük titreşimleri yakalarken tek darbeleri elemekte, sarsıntının bittiğini 1 saniyenin altında algılamaktadır. Aynı web arayüzünün WiFi ağı, ev ağı ve USB kablo üzerinden çalışması cihazı farklı ortamlarda kolay kullanılır kılmıştır.'),
  P('Gelecekte cihaza durumu gösteren bir OLED ekran, sarsıntıda maket evin kapısını açan bir servo motor ve gaz vanası benzetimi için bir röle eklenebilir. Olayların ThingSpeak veya MQTT ile bir buluta kaydedilmesi, ESP32’ye geçilerek uzaktan yazılım güncellemesi (OTA) ve birden fazla cihazın birbirine haber verdiği bir ağ kurulması da planlanan geliştirmelerdir.'),

  H1('Kaynaklar'),
  ...[
    'Wald, D. J., Quitoriano, V., Heaton, T. H., Kanamori, H. (1999). Relationships between peak ground acceleration, peak ground velocity, and modified Mercalli intensity in California. __Earthquake Spectra__, 15(3), 557–564.',
    'Allen, R. M., Kanamori, H. (2003). The potential for earthquake early warning in southern California. __Science__, 300(5620), 786–789.',
    'Allen, R. M., Melgar, D. (2019). Earthquake early warning: Advances, scientific challenges, and societal needs. __Annual Review of Earth and Planetary Sciences__, 47, 361–388.',
    'Cochran, E. S., Lawrence, J. F., Christensen, C., Jakka, R. S. (2009). The Quake-Catcher Network: Citizen science expanding seismic horizons. __Seismological Research Letters__, 80(1), 26–30.',
    'Kong, Q., Allen, R. M., Schreier, L., Kwon, Y.-W. (2016). MyShake: A smartphone seismic network for earthquake early warning and beyond. __Science Advances__, 2(2), e1501055.',
    'Farrar, C. R., Worden, K. (2012). __Structural Health Monitoring: A Machine Learning Perspective__. Wiley.',
    'Osterwalder, A., Pigneur, Y. (2010). __Business Model Generation__. John Wiley & Sons.',
    'Marz, N., Warren, J. (2015). __Big Data: Principles and Best Practices of Scalable Realtime Data Systems__. Manning.',
    'Kleppmann, M. (2017). __Designing Data-Intensive Applications__. O’Reilly Media.',
    'Kreps, J., Narkhede, N., Rao, J. (2011). Kafka: A distributed messaging system for log processing. __Proceedings of the NetDB Workshop__.',
    'Zaharia, M. ve ark. (2016). Apache Spark: A unified engine for big data processing. __Communications of the ACM__, 59(11), 56–65.',
    'Carbone, P., Katsifodimos, A., Ewen, S., Markl, V., Haridi, S., Tzoumas, K. (2015). Apache Flink: Stream and batch processing in a single engine. __Bulletin of the IEEE Computer Society Technical Committee on Data Engineering__, 38(4), 28–38.',
    'OASIS (2014). __MQTT Version 3.1.1__. OASIS Standard (Ed. A. Banks, R. Gupta).',
    'InvenSense (2013). __MPU-6000 and MPU-6050 Product Specification__, Revision 3.4.',
    'Espressif Systems. __ESP8266EX Datasheet__.',
    'Fowler, M. (2003). __UML Distilled: A Brief Guide to the Standard Object Modeling Language__ (3. baskı). Addison-Wesley.',
    'Telegram. __Telegram Bot API__. https://core.telegram.org/bots/api (Erişim: 16.12.2026).',
    'WICG. __Web Serial API__ (taslak belirtim). https://wicg.github.io/serial/ (Erişim: 16.12.2026).',
    'Cheshire, S., Krochmal, M. (2013). __Multicast DNS__. RFC 6762, IETF.',
  ].map(k => new Paragraph({ children: kosu(k, { size: 20 }), numbering: { reference: 'kaynak', level: 0 }, alignment: AlignmentType.LEFT, spacing: { after: 50 } })),
];

// ---------- icindekiler (sayfa numaralari ilk PDF'ten alinip icindekiler_sayfa.json'a yazilir) ----------
const TOC_DOSYA = path.join(__dirname, 'icindekiler_sayfa.json');
const tocSayfa = fs.existsSync(TOC_DOSYA) ? JSON.parse(fs.readFileSync(TOC_DOSYA, 'utf8')) : {};
const METIN_GEN = 11906 - 2 * 1418;
const icindekiler = [
  new Paragraph({ heading: HeadingLevel.HEADING_1, children: [new TextRun('İçindekiler')] }),
  ...basliklar.map(([d, t]) => {
    const o = { bold: d === 1, size: d === 1 ? 21 : 20 };
    return new Paragraph({
      tabStops: [{ type: TabStopType.RIGHT, position: METIN_GEN, leader: LeaderType.DOT }],
      indent: { left: d === 1 ? 0 : 400 }, spacing: { before: d === 1 ? 60 : 0, after: 0, line: 240, lineRule: LineRuleType.AUTO },
      children: [new TextRun({ text: t, ...o }), new TextRun({ children: [new Tab(), String(tocSayfa[t] ?? '0')], ...o })],
    });
  }),
  SAYFA(),
];
govde.splice(govde.indexOf('ICINDEKILER'), 1, ...icindekiler);

// ---------- belge ----------
const sayfaNo = new Footer({ children: [new Paragraph({ alignment: AlignmentType.CENTER, children: [new TextRun({ children: [PageNumber.CURRENT], size: 20 })] })] });
const dikey = { page: { size: { width: 11906, height: 16838 }, margin: { top: 1418, bottom: 1418, left: 1418, right: 1418 } } };
const doc = new Document({
  creator: 'Deprem Dedektörü proje grubu', title: 'IoT Tabanlı Deprem (Sarsıntı) Dedektörü – Proje Raporu', language: 'tr-TR',
  styles: {
    default: { document: { run: { font: FONT, size: 22 }, paragraph: { spacing: { line: 276, lineRule: LineRuleType.AUTO } } } },
    paragraphStyles: [
      { id: 'Heading1', name: 'Heading 1', basedOn: 'Normal', next: 'Normal', quickFormat: true,
        run: { font: FONT, size: 28, bold: true, color: '1F3B5A' }, paragraph: { spacing: { before: 280, after: 120 }, keepNext: true, keepLines: true, outlineLevel: 0 } },
      { id: 'Heading2', name: 'Heading 2', basedOn: 'Normal', next: 'Normal', quickFormat: true,
        run: { font: FONT, size: 24, bold: true, color: '2F5D8A' }, paragraph: { spacing: { before: 200, after: 80 }, keepNext: true, keepLines: true, outlineLevel: 1 } },
    ],
  },
  numbering: { config: [
    { reference: 'madde', levels: [{ level: 0, format: LevelFormat.BULLET, text: '•', alignment: AlignmentType.LEFT, style: { paragraph: { indent: { left: 567, hanging: 283 } } } }] },
    { reference: 'sira', levels: [{ level: 0, format: LevelFormat.DECIMAL, text: '%1.', alignment: AlignmentType.LEFT, style: { paragraph: { indent: { left: 567, hanging: 340 } } } }] },
    { reference: 'sira2', levels: [{ level: 0, format: LevelFormat.DECIMAL, text: '%1.', alignment: AlignmentType.LEFT, style: { paragraph: { indent: { left: 567, hanging: 340 } } } }] },
    { reference: 'sira3', levels: [{ level: 0, format: LevelFormat.DECIMAL, text: '%1.', alignment: AlignmentType.LEFT, style: { paragraph: { indent: { left: 567, hanging: 340 } } } }] },
    { reference: 'kaynak', levels: [{ level: 0, format: LevelFormat.DECIMAL, text: '[%1]', alignment: AlignmentType.LEFT, style: { paragraph: { indent: { left: 567, hanging: 567 } } } }] },
  ] },
  sections: [
    { properties: { ...dikey, titlePage: true }, footers: { default: sayfaNo, first: new Footer({ children: [] }) }, children: kapak },
    { properties: dikey, footers: { default: sayfaNo }, children: govde },
    { properties: { page: { size: { width: 11906, height: 16838, orientation: PageOrientation.LANDSCAPE }, margin: { top: 1134, bottom: 1134, left: 1134, right: 1134 } } },
      footers: { default: sayfaNo }, children: yatay },
    { properties: dikey, footers: { default: sayfaNo }, children: [...son, ...son2] },
  ],
});
Packer.toBuffer(doc).then(b => { fs.writeFileSync(CIKTI, b); console.log('yazildi', CIKTI, b.length); });
