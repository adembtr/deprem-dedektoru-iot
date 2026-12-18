// Deprem (sarsinti) dedektoru - WiFi + canli web grafigi surumu
// NodeMCU (ESP8266) + MPU6050 + buzzer (2N2222 ile) + kirmizi LED + buton
//
// Kart kendi WiFi agini acar: "Deprem" (sifresiz). Bilgisayar ya da telefon bu aga baglaninca
// sayfa kendiliginden acilir (otel WiFi'si gibi). Acilmazsa adres: 192.168.4.1  ya da  deprem.local
// Kablo sadece elektrik verir; ev interneti gerekmez. USB ile grafik (bu PC'de): Proje/grafik_usb.py
// Istege bagli: sayfadan ev/okul WiFi'si girilirse ayni agdaki PC'ler deprem.local ile acar ve
// Telegram botu calisir (deprem olunca telefona mesaj; /durum /sustur /test /sim komutlari).
// Bulut (istege bagli, anahtarlar sayfadan girilir): Blynk = telefon uygulamasi (canli deger, alarm bildirimi,
// sustur / canli izle dugmeleri, esik ayari); ThingSpeak = uzun sureli bulut veritabani (dakikada bir ozet + her sarsinti).
//
// Baglantilar:
//   MPU6050  VCC->3V  GND->G  SCL->D1  SDA->D2
//   Buzzer   D5 -> 1K -> transistor B   (E -> GND, C -> buzzer -, buzzer + -> 5V)
//   Kirmizi LED  D6 -> 220R -> LED -> GND
//   Yesil LED    D7 -> 220R -> LED -> GND   (istege bagli)
//   Buton        D3 <-> GND  (alarmi susturur)
//
// Alarm akisi: SAKIN -> DEPREM (sarsinti surdukce ses + hizli yanip sonen isik) -> SARSINTI DURDU (ses kesilir,
//   isik belirlenen sure yanip sonmeye devam eder: artci uyarisi) -> SAKIN. Her adim olay gunlugune yazilir.
// Seri port (115200) komutlari: e0.03 = esik, b0..b7 = ses, d30 = uyari isigi suresi (sn, 0 = butona kadar),
//   v80 = ses seviyesi (%), s = sustur / isigi kapat, t = sesi dene, c = kalibre et, x8 = 8 sn deprem simulasyonu,
//   j = durum + olay gunlugu JSON, w = grafik JSON
// Buton: kisa bas = alarmi sustur / uyari isigini kapat (ikisi de yoksa sesi dener), 2 sn basili tut = kalibre et

#include <Wire.h>
#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <DNSServer.h>
#include <WiFiClientSecure.h>
#include <ESP8266HTTPClient.h>
#include <time.h>
// Blynk (telefon uygulamasi). Sablon kimligi gizli degildir; cihaz anahtari (Auth Token) kodda degil, sayfadan girilir.
#define BLYNK_TEMPLATE_ID   "TMPL64ZHdV7H_"
#define BLYNK_TEMPLATE_NAME "Deprem Dedektoru"
#define BLYNK_NO_BUILTIN                 // uygulama kartin pinlerine dogrudan dokunamasin
#define BLYNK_NO_DEFAULT_BANNER
#include <BlynkSimpleEsp8266.h>
#include "sayfa.h"

const uint8_t MPU_ADR = 0x68;

const int BUZZER_PIN  = D5;
const int KIRMIZI_LED = D6;
const int YESIL_LED   = D7;
const int BUTON_PIN   = D3;

// Algilama ayarlari
float    esik         = 0.02;   // titresim esigi (g): duvar hafifce sallansa bile yakalar; web sayfasindan degistirilebilir
uint8_t  sesTipi      = 7;      // 0 siren, 1 hizli bip, 2 iki ton, 3 sessiz, 4 surekli, 5 polis, 6 yukselen, 7 siddete gore
const uint8_t SES_SAYISI = 8;
uint16_t alarmSureSn  = 30;     // sarsinti durduktan sonra uyari isigi kac sn yansin (0 = butona basana kadar)
uint8_t  sesSeviye    = 100;    // ses seviyesi (%)
const int      TETIK_PUAN   = 200;   // ~0.2 sn net esik ustu = deprem (tek bir vurus yine alarm vermez)
const uint32_t SES_BIRAKMA_MS = 500;   // bu kadar sure esik asilmazsa sarsinti "durdu" sayilir, ses kesilir

float bx, by, bz;            // durgun haldeki ivme (yer cekimi), g
float titresim = 0;          // yumusatilmis titresim siddeti (g)
float olayTepe = 0;          // son sarsintinin en yuksek degeri
float adayTepe = 0;          // alarm oncesi esik asimlarinin en yuksegi
float siddetTepe = 0;        // son ~2 saniyenin en yuksek titresimi (yavasca soner)
uint8_t seviye = 0;          // 0 yok, 1 hafif, 2 orta, 3 siddetli
int   puan = 0;              // esik ustunde gecen sure puani
uint32_t sonSarsinti = 0;
uint32_t testBitis = 0;
bool alarm = false;
bool susturuldu = false;
bool uyari = false;            // sarsinti durdu, isik yanip sonuyor (ses yok)
uint32_t uyariBas = 0;
uint32_t bootId = 0;           // her acilista rastgele: sayfa kartin yeniden basladigini anlar
uint32_t simBas = 0, simSure = 1, simBitis = 0;  // deprem simulasyonu
bool simOlay = false;          // su anki olay simulasyon mu

// Sensorun diger olcumleri
uint8_t mpuKimlik = 0x68;               // WHO_AM_I (0x68 = MPU6050)
float sicaklik = 0;                     // sensor cipinin sicakligi (C)
float gxo = 0, gyo = 0, gzo = 0;        // jiroskop sifir hatasi
float donme = 0;                        // donme hizi (derece/sn)
float cx = 0, cy = 0, cz = 1;           // kalibrasyondaki yer cekimi yonu
float ex = 0, ey = 0, ez = 1;           // yavas suzulmus yer cekimi (egim icin)
float egimX = 0, egimY = 0, egim = 0;   // X/Y eksen egimi, kalibrasyondan beri toplam egilme (derece)
bool  egik = false, dusuyor = false;
uint32_t egikBas = 0, dusmeBas = 0, sonDusmeKayit = 0, sonEgikKayit = 0;
float sdx = 0, sdy = 0, sdz = 0;        // son dinamik ivme (grafik icin)
float Sxx = 0, Syy = 0, Szz = 0, Sxy = 0;  // son ~0.5 sn'nin hareket kovaryansi
float yonAci = 0;                       // baskin yatay hareket yonu (derece, +X'ten +Y'ye)
float dikeyPay = 0;                     // titresimin dikey (Z) payi (%)
float titresimHz = 0;                   // baskin titresim frekansi
float oynama = 0;                       // son ~0.1 sn ortalamasina gore oynama (cihaz sabit mi?)
float fx = 0, fy = 0, fz = 1;           // hizli suzulmus ivme (~0.1 sn ortalama)
int8_t isaret[3] = {0, 0, 0};
uint16_t gecis[3] = {0, 0, 0};
uint32_t pencereBas = 0;

// Olay gunlugu (son 30 kayit RAM'de, numarali; sayfa hepsini kendi tarafinda saklar)
// tur: 0 sarsinti durdu, 1 serbest dusus, 2 egilme, 3 kalibrasyon, 4 alarm susturuldu,
//      5 deprem basladi, 6 uyari bitti, 7 sistem acildi, 8 WiFi baglandi
struct Olay { uint32_t no, bas, sure; float pga, tepe, yon, frek, dikey; uint8_t tur, sim; };
const int OLAY_MAX = 30;
Olay olaylar[OLAY_MAX];
int olaySay = 0;
uint32_t adayBas = 0;
float adayPga = 0, olayPga = 0;
float Exx = 0, Eyy = 0, Ezz = 0, Exy = 0, frekToplam = 0;
int frekSay = 0;
// Telegram grafigi icin titresim izi: her 100 ms'nin en yuksek titresimi (mg), son 15 sn
const int IZ_MAX = 150;
uint16_t iz[IZ_MAX];
uint32_t izSay = 0, izZaman = 0;
uint16_t izTepe = 0;

// Kalibrasyon (arka planda, 2 sn)
int kalibreKalan = 0, kn = 0;
float ks[6];

// Grafik icin halka tampon (20 Hz)
const int TAMPON = 64;
float tampon[TAMPON];
int16_t tx[TAMPON], ty[TAMPON], tz[TAMPON];   // X/Y/Z dinamik ivme (mg)
uint32_t sira = 0;

DNSServer dns;                          // her adi karta yonlendirir (sayfa kendiliginden acilsin)
const IPAddress AP_IP(192, 168, 4, 1);
const char AG_ADI[] = "Deprem";
uint8_t sonCihazSay = 0;
// Ev / okul WiFi'si (istege bagli): kart bu aga da baglanirsa ayni agdaki PC "deprem.local" yazarak acar, PC'nin interneti kesilmez
struct WifiAyar { uint32_t imza; char ssid[33]; char sifre[65]; };
const uint32_t WIFI_IMZA = 0x57F10001;
const int WIFI_ADRES = 64;               // EEPROM'da ayarlarin hemen arkasi
WifiAyar evAg;                           // kayitli ag (imza yoksa bos)
uint8_t  staDurum = 0;                   // 0 kayitli ag yok / vazgecildi, 1 baglaniyor, 2 bagli
uint32_t staBas = 0, staKopma = 0;
bool     taramaIstendi = false;
// Telegram botu (ayrintisi asagida "Telegram botu" bolumunde)
struct TgAyar { uint32_t imza; char token[64]; int64_t sohbet; };
const uint32_t TG_IMZA = 0x7E1E0001;
const int TG_ADRES = 176;              // EEPROM: ayarlar (0) + WiFi (64) arkasi
TgAyar tg;
uint8_t  tgDurum = 0;                  // 0 kapali, 1 internet bekleniyor, 2 /start bekleniyor, 3 hazir, 4 anahtar gecersiz, 5 baglanti sorunu
String   tgBotAdi;
int64_t  tgOfset = 0;                  // okunan son mesaj + 1
bool     tgTanindi = false, tgSelam = false;
uint32_t tgSonYoklama = 0, tgHataZamani = 0;
uint8_t  tgHataSay = 0;
const uint8_t TG_KUYRUK = 6;
String   tgKuyruk[TG_KUYRUK];          // gonderilecek mesajlar (basta \x01 = HTML tablo, \x02 = grafik resmi)
int      tgSonKod = 0;                 // son istegin HTTP kodu
uint8_t  tgKuyrukSay = 0;
BearSSL::WiFiClientSecure tgIstemci;
HTTPClient tgHttp;
bool     tgIstemciHazir = false;
ESP8266WebServer sunucu(80);
bool sunucuAcik = false;
// Bulut: Blynk (telefon uygulamasi) + ThingSpeak (uzun sureli veritabani). Anahtarlar EEPROM'da, kodda yok.
// Blynk sanal pinleri: V0 titresim (g), V1 durum (0 sakin, 1 deprem, 2 uyari), V2 sarsinti sayisi,
//   V3 esik (g, uygulamadan ayarlanir), V4 kontrol (1 sustur, 2 canli izle 2 dk, 3 sesi dene)
// Ucretsiz Blynk ayda ~30.000 mesaj verir: titresim normalde 5 dk'da bir, deprem / canli izlemede saniyede bir gider.
struct BulutAyar { uint32_t imza; char blynk[36]; char ts[20]; };
const uint32_t BULUT_IMZA = 0xB1C10001;
const int BULUT_ADRES = 256;           // Telegram (176) arkasi
BulutAyar bulut;
struct Sayac { uint32_t imza; uint32_t sarsinti; };
const uint32_t SAYAC_IMZA = 0x5A7A0001;
const int SAYAC_ADRES = 320;
uint32_t sarsintiSay = 0;              // toplam gercek sarsinti (simulasyon sayilmaz), elektrik kesilse de kalir
uint32_t okumaSay = 0;                 // acilistan beri sensor okuma sayisi
uint8_t  blDurum = 0;                  // Blynk: 0 kapali, 1 internet bekleniyor, 2 baglaniyor, 3 bagli, 4 anahtar gecersiz
bool     blBasladi = false;
uint32_t blDeneme = 0;
uint8_t  blHata = 0;
uint32_t canliBitis = 0;               // uygulamadan "canli izle": bu zamana kadar saniyede bir titresim gider
float    blTepe = 0;                   // Blynk'e son gonderimden beri en yuksek titresim
int      blSonDurum = -1;
uint32_t blSonSay = 0xFFFFFFFF;
float    blSonEsik = -1;
uint8_t  tsDurum = 0;                  // ThingSpeak: 0 kapali, 1 internet bekleniyor, 2 calisiyor, 3 reddedildi, 4 baglanti yok
uint32_t tsSon = 0, tsKayit = 0;       // son gonderim zamani, ThingSpeak'teki son kayit numarasi
float    tsTepe = 0, tsToplam = 0;     // bu araliktaki en yuksek ve toplam titresim
uint32_t tsOrnek = 0;                  // bu araliktaki okuma sayisi
bool     tsOlayBekliyor = false;       // sarsinti bitti: ilk firsatta (15 sn kurali) ayrintisiyla gonder
float    tsOlayPga = 0;

// ---------------- Ayarlar (kalici) ----------------
struct Ayar { uint32_t imza; float esik; uint8_t ses; uint16_t sure; uint8_t seviye; };
const uint32_t IMZA = 0xDE9E0005;
const uint32_t ESKI_IMZA = 0xDE9E0004;  // hassasiyet artirildi: eski kayittaki esik bir kere 0.02'ye iner

void ayarYukle() {
  EEPROM.begin(336);
  Ayar a;
  EEPROM.get(0, a);
  if ((a.imza == IMZA || a.imza == ESKI_IMZA) && a.esik >= 0.005 && a.esik <= 1.0) {
    esik = a.esik;
    sesTipi = a.ses % SES_SAYISI;
    if (a.sure == 0 || (a.sure >= 10 && a.sure <= 600)) alarmSureSn = a.sure;  // eski kisa alarm suresi gecersiz
    if (a.seviye >= 5 && a.seviye <= 100) sesSeviye = a.seviye;
    if (a.imza == ESKI_IMZA) {  // diger ayarlar korunur, sadece esik yeni hassas degere iner
      esik = min(esik, 0.02f);
      Ayar y{IMZA, esik, sesTipi, alarmSureSn, sesSeviye};
      EEPROM.put(0, y);
      EEPROM.commit();
    }
  }
}
void ayarKaydet() {
  Ayar a{IMZA, esik, sesTipi, alarmSureSn, sesSeviye};
  EEPROM.put(0, a);
  EEPROM.commit();
}
void esikAyarla(float e) {
  if (e >= 0.005 && e <= 1.0) { esik = e; ayarKaydet(); Serial.printf("# Esik: %.3f g\n", esik); }
}
void sesAyarla(int s) {
  if (s >= 0 && s < SES_SAYISI) { sesTipi = s; ayarKaydet(); Serial.printf("# Ses tipi: %d\n", sesTipi); }
}
void sureAyarla(int sn) {
  if (sn == 0 || (sn >= 10 && sn <= 600)) { alarmSureSn = sn; ayarKaydet(); Serial.printf("# Uyari isigi suresi: %d sn\n", alarmSureSn); }
}
void sesSeviyeAyarla(int s) {
  if (s >= 5 && s <= 100) { sesSeviye = s; ayarKaydet(); Serial.printf("# Ses seviyesi: %d\n", sesSeviye); }
}

// ---------------- Olay gunlugu ----------------
void olayJson(String &j, int no) {  // tek kayit
  const Olay &o = olaylar[(no - 1) % OLAY_MAX];
  j += F("{\"no\":"); j += o.no;
  j += F(",\"k\":"); j += (int)o.tur;
  j += F(",\"b\":"); j += o.bas;
  j += F(",\"s\":"); j += o.sure;
  j += F(",\"p\":"); j += String(o.pga, 3);
  j += F(",\"t\":"); j += String(o.tepe, 3);
  j += F(",\"w\":"); j += (int)lroundf(o.yon);
  j += F(",\"z\":"); j += (int)lroundf(o.dikey);
  j += F(",\"f\":"); j += String(o.frek, 1);
  j += F(",\"sim\":"); j += (int)o.sim;
  j += '}';
}

void olaylarJson(String &j, uint32_t son) {  // "son" numarasindan sonraki kayitlar, eskiden yeniye
  j += F("\"olaylar\":[");
  int ilk = max(1, olaySay - OLAY_MAX + 1);
  if (son < (uint32_t)olaySay && (int)son + 1 > ilk) ilk = son + 1;
  if (son >= (uint32_t)olaySay) ilk = olaySay + 1;
  for (int no = ilk; no <= olaySay; no++) {
    if (no > ilk) j += ',';
    olayJson(j, no);
  }
  j += ']';
}

void olayKaydet(uint8_t tur, uint32_t bas, uint32_t sure, float pga, float tepe, float yon, float frek, float dikey) {
  olaySay++;
  Olay &o = olaylar[(olaySay - 1) % OLAY_MAX];
  o.no = olaySay; o.tur = tur; o.bas = bas; o.sure = sure; o.pga = pga; o.tepe = tepe;
  o.yon = yon; o.frek = frek; o.dikey = dikey;
  o.sim = (tur == 0 || tur == 4 || tur == 5 || tur == 6) && simOlay;
  String j;
  j.reserve(170);
  j += F("#O ");
  olayJson(j, olaySay);
  Serial.println(j);  // USB grafigi olayi aninda alir
  tgOlay(o);          // Telegram'a da yaz (baglantisi varsa)
  bulutOlay(o);       // Blynk bildirimi, sayac, ThingSpeak
}

// Sustur: alarm caliyorsa sesi keser (isik devam eder); uyari isigi yaniyorsa onu kapatir
void susturVeyaKapat() {
  if (alarm && !susturuldu) {
    susturuldu = true;
    olayKaydet(4, millis(), 0, 0, 0, 0, 0, 0);
  } else if (uyari) {
    uyari = false;
    olayKaydet(6, millis(), 0, 0, 0, 0, 0, 0);
  }
}

// Deprem simulasyonu: gercek sallamadan akisi gostermek icin (yavasca guclenip sonen salinim)
void simBaslat(int sn) {
  sn = constrain(sn, 3, 20);
  simBas = millis();
  simSure = sn * 1000UL;
  simBitis = simBas + simSure;
  Serial.printf("# Deprem simulasyonu: %d sn\n", sn);
}

// ---------------- MPU6050 ----------------
void mpuYaz(uint8_t reg, uint8_t deger) {
  Wire.beginTransmission(MPU_ADR);
  Wire.write(reg);
  Wire.write(deger);
  Wire.endTransmission();
}

uint8_t mpuOkuBayt(uint8_t reg) {
  Wire.beginTransmission(MPU_ADR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return 0;
  if (Wire.requestFrom(MPU_ADR, (uint8_t)1) != 1) return 0;
  return Wire.read();
}

// Tek seferde 14 bayt: ivme (x,y,z), sicaklik, jiroskop (x,y,z)
bool mpuOku(float &ax, float &ay, float &az, float &tc, float &gx, float &gy, float &gz) {
  Wire.beginTransmission(MPU_ADR);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU_ADR, (uint8_t)14) != 14) return false;
  int16_t r[7];
  for (int i = 0; i < 7; i++) {
    uint8_t yuksek = Wire.read();
    uint8_t dusuk = Wire.read();
    r[i] = (int16_t)((yuksek << 8) | dusuk);
  }
  // Bozuk okuma: buzzer calarken I2C hattina parazit biner, okumanin bir kismi 0 (ya da hep 1) gelir; at
  if ((r[0] == 0 && r[1] == 0 && r[2] == 0) || (r[0] == -1 && r[1] == -1 && r[2] == -1)) return false;
  if (r[3] == 0 && r[4] == 0 && r[5] == 0 && r[6] == 0) return false;  // sicaklik + jiroskop tam 0 olamaz
  ax = r[0] / 4096.0f; ay = r[1] / 4096.0f; az = r[2] / 4096.0f;      // ivme, +-8g olcek (sert sallamada doymaz)
  tc = mpuKimlik == 0x68 ? r[3] / 340.0f + 36.53f : r[3] / 333.87f + 21.0f;  // MPU6050 / MPU6500 formulu
  gx = r[4] / 131.0f; gy = r[5] / 131.0f; gz = r[6] / 131.0f;          // jiroskop, +-250 derece/sn
  if (sicaklik != 0 && fabsf(tc - sicaklik) > 4) return false;          // sicaklik bir anda 4 derece ziplamaz: bozuk okuma
  return true;
}

// Sensor ayarlari (acilista ve sensor parazitle sifirlanirsa tekrar)
void mpuKur() {
  mpuYaz(0x6B, 0x00);  // uyandir
  mpuYaz(0x19, 9);     // 100 Hz ornekleme
  mpuYaz(0x1A, 0x04);  // 21 Hz alcak geciren filtre (buzzer titresimini de bastirir)
  mpuYaz(0x1B, 0x00);  // jiroskop olcegi +-250 derece/sn
  mpuYaz(0x1C, 0x10);  // ivme olcegi +-8g
}

float ortanca3(float a, float b, float c) { return max(min(a, b), min(max(a, b), c)); }

// ---------------- Kisa melodiler: (frekans Hz, sure ms) ciftleri, sure 0 = bitti ----------------
const uint16_t MEL_HAZIR[] = {1568, 100, 2093, 160, 0, 0};
const uint16_t MEL_BIP[]   = {2000, 90, 0, 0};
const uint16_t MEL_DUSME[] = {2400, 90, 1800, 90, 1200, 90, 700, 250, 0, 0};
const uint16_t MEL_EGIK[]  = {900, 150, 0, 100, 900, 150, 0, 0};
const uint16_t *melodi = nullptr;
uint32_t melodiBas = 0;
void melodiCal(const uint16_t *m) { melodi = m; melodiBas = millis(); }

// ---------------- Kalibrasyon (2 sn, algilama dongusu icinde) ----------------
void kalibreBaslat() {
  kalibreKalan = 200;
  kn = 0;
  for (float &v : ks) v = 0;
  alarm = false; susturuldu = false; uyari = false; puan = 0; titresim = 0;
  Serial.println(F("# Kalibrasyon: 2 saniye masaya dokunmayin..."));
}

void kalibreBitir() {
  float n = kn ? kn : 1;
  bx = cx = ex = fx = ks[0] / n;
  by = cy = ey = fy = ks[1] / n;
  bz = cz = ez = fz = ks[2] / n;
  gxo = ks[3] / n; gyo = ks[4] / n; gzo = ks[5] / n;
  egik = false; egikBas = 0; egim = 0;
  Sxx = Syy = Szz = Sxy = 0;
  Serial.printf("# Durgun ivme: x=%.3f y=%.3f z=%.3f g, jiroskop sifiri: %.2f %.2f %.2f derece/sn, sicaklik %.1f C\n",
                bx, by, bz, gxo, gyo, gzo, sicaklik);
  Serial.printf("# Hazir. Esik %.3f g, ses tipi %d, uyari isigi %d sn, ses seviyesi %d. Masayi sallayin.\n",
                esik, sesTipi, alarmSureSn, sesSeviye);
  olayKaydet(3, millis(), 0, 0, 0, 0, 0, 0);
  melodiCal(MEL_HAZIR);
}

// ---------------- Ses ve isik ----------------
// Buzzer'i PWM ile surer: guc 128 = %50 doluluk = en yuksek ses, daha kucuk = daha kisik
void sesCal(int frekans, int guc) {
  if (frekans <= 0 || guc <= 0) { analogWrite(BUZZER_PIN, 0); digitalWrite(BUZZER_PIN, LOW); return; }
  analogWriteFreq(frekans);
  analogWrite(BUZZER_PIN, guc);
}
void sesKapat() { sesCal(0, 0); }

void cikislar(uint32_t simdi) {
  static uint32_t sonGuncelle = 0;
  static int sonFrekans = 0, sonGuc = 0, sonLed = -1;
  bool test = (int32_t)(testBitis - simdi) > 0;
  bool calsin = (alarm && !susturuldu) || test;
  uint8_t sv = seviye;
  if (test) {  // denemede uc seviyeyi sirayla goster
    uint32_t gecen = 2500 - (testBitis - simdi);
    sv = gecen < 830 ? 1 : (gecen < 1660 ? 2 : 3);
  }

  // Kirmizi LED: siddet arttikca daha parlak ve daha hizli yanip soner (PWM ile parlaklik)
  int led = 0;
  if (alarm || test) {
    int per = sv >= 3 ? 100 : (sv == 2 ? 250 : 500);
    int par = sv >= 3 ? 255 : (sv == 2 ? 140 : 40);
    led = ((simdi / per) % 2) ? par : 0;
  } else if (uyari) {
    led = ((simdi / 500) % 2) ? 160 : 0;    // sarsinti durdu: ses yok, isik yanip sonmeye devam eder
  } else if (kalibreKalan > 0) {
    led = ((simdi / 150) % 2) ? 25 : 0;     // kalibrasyon: hizli, soluk yanip sonme
  } else if (egik) {
    led = (simdi % 2000) < 120 ? 120 : 0;   // cihaz egik: 2 sn'de bir kisa yanar
  }
  if (led != sonLed) { analogWrite(KIRMIZI_LED, led); sonLed = led; }
  digitalWrite(YESIL_LED, (alarm || test || uyari) ? LOW : HIGH);

  if (simdi - sonGuncelle < 20) return;
  sonGuncelle = simdi;

  int frekans = 0, guc = 128;
  if (calsin) {
    switch (sesTipi) {
      case 0: {  // siren: 900-2600 Hz arasi inip cikar
        uint32_t f = simdi % 1200;
        float oran = f < 600 ? f / 600.0 : (1200 - f) / 600.0;
        frekans = 900 + (int)(1700 * oran);
        break;
      }
      case 1: frekans = ((simdi / 100) % 2) ? 2700 : 0; break;      // hizli bip
      case 2: frekans = ((simdi / 350) % 2) ? 2200 : 1200; break;   // iki ton
      case 4: frekans = 2700; break;                                 // surekli, tam ses
      case 5: {  // polis: hizli inip cikan siren
        uint32_t f = simdi % 400;
        float oran = f < 200 ? f / 200.0 : (400 - f) / 200.0;
        frekans = 1200 + (int)(1600 * oran);
        break;
      }
      case 6: {  // yukselen alarm: alttan uste kayar, kisa ara
        uint32_t f = simdi % 1000;
        frekans = f < 800 ? 500 + (int)(1800 * f / 800.0) : 0;
        break;
      }
      case 7: {  // siddete gore: hafif = yavas ve kisik, orta = hizli, siddetli = tam ses siren
        if (sv <= 1)      { frekans = (simdi % 600) < 200 ? 1800 : 0; guc = 12; }
        else if (sv == 2) { frekans = (simdi % 300) < 150 ? 2300 : 0; guc = 45; }
        else {
          uint32_t f = simdi % 500;
          float oran = f < 250 ? f / 250.0 : (500 - f) / 250.0;
          frekans = 1500 + (int)(1400 * oran);
          guc = 128;
        }
        break;
      }
      default: frekans = 0;                                          // sessiz
    }
  } else if (melodi) {  // hazir / dusme / egilme bildirimi
    uint32_t gecen = simdi - melodiBas, t = 0;
    const uint16_t *m = melodi;
    while (m[1] && gecen >= t + m[1]) { t += m[1]; m += 2; }
    if (m[1]) frekans = m[0]; else melodi = nullptr;
  }
  if (frekans > 0) guc = max(1, guc * sesSeviye / 100);
  if (frekans != sonFrekans || guc != sonGuc) {
    sesCal(frekans, guc);
    sonFrekans = frekans;
    sonGuc = guc;
  }
}

// ---------------- Algilama ----------------
void algila(uint32_t simdi) {
  float ax, ay, az, tc, gx, gy, gz;
  static int hataSay = 0;
  if (!mpuOku(ax, ay, az, tc, gx, gy, gz)) {
    if (++hataSay >= 20) {  // 0.2 sn hic gecerli okuma yok: sensoru yeniden ayarla
      mpuKur();
      hataSay = 0;
      sicaklik = 0;  // sicakligi yeniden ogren
      Serial.println(F("# Sensor yeniden ayarlandi"));
    }
    return;
  }
  hataSay = 0;

  // Tek ornekli parazit sivrilerini ortanca (3 ornek) filtresiyle at; gercek sarsinti etkilenmez
  static float hx[3], hy[3], hz[3];
  static int hi = 0, hn = 0;
  hx[hi] = ax; hy[hi] = ay; hz[hi] = az;
  hi = (hi + 1) % 3;
  if (hn < 3) hn++;
  if (hn == 3) {
    ax = ortanca3(hx[0], hx[1], hx[2]);
    ay = ortanca3(hy[0], hy[1], hy[2]);
    az = ortanca3(hz[0], hz[1], hz[2]);
  }
  sicaklik = sicaklik == 0 ? tc : sicaklik * 0.99f + tc * 0.01f;

  if (kalibreKalan > 0) {
    ks[0] += ax; ks[1] += ay; ks[2] += az; ks[3] += gx; ks[4] += gy; ks[5] += gz;
    kn++;
    if (--kalibreKalan == 0) kalibreBitir();
    return;
  }

  // Deprem simulasyonu: X ekseninde 3 Hz, Y'de 2 Hz salinim; genligi yavasca artar, sonunda aniden durur
  if ((int32_t)(simBitis - simdi) > 0) {
    float t = simdi / 1000.0f, oran = (simdi - simBas) / (float)simSure;
    float a = 1.2f * min(1.0f, oran / 0.5f);
    ax += a * sinf(2 * PI * 3.0f * t);
    ay += 0.5f * a * sinf(2 * PI * 2.0f * t + 1.0f);
  }

  // Jiroskop: donme hizi
  gx -= gxo; gy -= gyo; gz -= gzo;
  donme = donme * 0.9f + sqrtf(gx * gx + gy * gy + gz * gz) * 0.1f;

  // Egim: yavas suzulmus yer cekimi yonu
  ex = ex * 0.98f + ax * 0.02f;
  ey = ey * 0.98f + ay * 0.02f;
  ez = ez * 0.98f + az * 0.02f;
  float en = sqrtf(ex * ex + ey * ey + ez * ez), cn = sqrtf(cx * cx + cy * cy + cz * cz);
  if (en > 0.1f && cn > 0.1f) {
    egimX = asinf(constrain(ex / en, -1.0f, 1.0f)) * 57.2958f;
    egimY = asinf(constrain(ey / en, -1.0f, 1.0f)) * 57.2958f;
    egim = acosf(constrain((ex * cx + ey * cy + ez * cz) / (en * cn), -1.0f, 1.0f)) * 57.2958f;
  }
  if (egim > 15 && !alarm) {   // sallanirken yer cekimi tahmini bozulur, egilme sayilmaz
    if (!egikBas) egikBas = simdi;
    if (!egik && simdi - egikBas > 1500 && simdi - sonEgikKayit > 5000) {
      egik = true;
      sonEgikKayit = simdi;
      olayKaydet(2, egikBas, 0, 0, egim, 0, 0, 0);
      melodiCal(MEL_EGIK);
      Serial.printf("# Cihaz egildi: %.0f derece\n", egim);
    }
  } else if (egim < 10) {
    egikBas = 0;
    egik = false;
  }

  // Serbest dusus: toplam ivme sifira yaklasirsa cihaz dusuyordur
  float toplam = sqrtf(ax * ax + ay * ay + az * az);
  if (toplam < 0.4f && !alarm) {   // sallanirken anlik dusukler dusme sayilmaz
    if (!dusmeBas) dusmeBas = simdi;
    if (!dusuyor && simdi - dusmeBas >= 100 && simdi - sonDusmeKayit > 5000) {
      dusuyor = true;
      sonDusmeKayit = simdi;
      olayKaydet(1, dusmeBas, 0, 0, toplam, 0, 0, 0);
      melodiCal(MEL_DUSME);
      Serial.println(F("# Serbest dusus algilandi!"));
    }
  } else if (toplam > 0.8f) {
    dusmeBas = 0;
    dusuyor = false;
  }

  // Titresim siddeti
  float dx = ax - bx, dy = ay - by, dz = az - bz;
  sdx = dx; sdy = dy; sdz = dz;
  float anlik = sqrtf(dx * dx + dy * dy + dz * dz);
  titresim = titresim * 0.85f + anlik * 0.15f;
  siddetTepe = max(titresim, siddetTepe * 0.995f);
  uint16_t mg = (uint16_t)min(titresim * 1000.0f, 60000.0f);   // Telegram grafigi icin iz
  if (mg > izTepe) izTepe = mg;
  if (simdi - izZaman >= 100) { iz[izSay % IZ_MAX] = izTepe; izSay++; izTepe = 0; izZaman = simdi; }

  // Hareket yonu: son ~0.5 sn'nin kovaryansindan baskin eksen
  Sxx = Sxx * 0.98f + dx * dx * 0.02f;
  Syy = Syy * 0.98f + dy * dy * 0.02f;
  Szz = Szz * 0.98f + dz * dz * 0.02f;
  Sxy = Sxy * 0.98f + dx * dy * 0.02f;
  float yatay = Sxx + Syy;
  if (yatay > 1e-7f) {
    yonAci = 0.5f * atan2f(2 * Sxy, Sxx - Syy) * 57.2958f;
    if (yonAci < 0) yonAci += 180;
  }
  dikeyPay = (yatay + Szz) > 1e-7f ? Szz / (yatay + Szz) * 100 : 0;

  // Frekans: 1 sn'lik pencerede en cok sallanan eksenin sifir gecisleri
  float his = max(0.004f, esik * 0.3f);
  float d3[3] = {dx, dy, dz};
  for (int i = 0; i < 3; i++) {
    int8_t s = d3[i] > his ? 1 : (d3[i] < -his ? -1 : 0);
    if (s && s != isaret[i]) {
      if (isaret[i]) gecis[i]++;
      isaret[i] = s;
    }
  }
  if (simdi - pencereBas >= 1000) {
    int en3 = Sxx >= Syy ? (Sxx >= Szz ? 0 : 2) : (Syy >= Szz ? 1 : 2);
    titresimHz = titresim > esik * 0.5f ? gecis[en3] / 2.0f / ((simdi - pencereBas) / 1000.0f) : 0;
    if ((alarm || puan > 0) && titresimHz > 0) { frekToplam += titresimHz; frekSay++; }
    gecis[0] = gecis[1] = gecis[2] = 0;
    pencereBas = simdi;
  }

  // Durgun hal: sakinken yavasca uyar; sallanirken uymaz (sert sallamada sensor doyar, taban kayardi).
  // Cihaz egilip sabit kaldiysa (oynama yok ama titresim var) yeni duruma hizlica uyar, alarm takili kalmaz.
  fx = fx * 0.9f + ax * 0.1f;
  fy = fy * 0.9f + ay * 0.1f;
  fz = fz * 0.9f + az * 0.1f;
  float ox = ax - fx, oy = ay - fy, oz = az - fz;
  oynama = oynama * 0.8f + sqrtf(ox * ox + oy * oy + oz * oz) * 0.2f;
  float k = titresim < esik * 0.5f ? 0.005f : (oynama < esik * 0.5f ? 0.05f : 0.0f);
  bx = bx * (1 - k) + ax * k;
  by = by * (1 - k) + ay * k;
  bz = bz * (1 - k) + az * k;

  if (titresim > esik) {
    if (!alarm && puan == 0) {  // yeni bir olay basliyor
      adayTepe = 0; adayPga = 0; adayBas = simdi;
      Exx = Eyy = Ezz = Exy = 0; frekToplam = 0; frekSay = 0;
    }
    puan = min(puan + 10, 1000);
    sonSarsinti = simdi;
    if (titresim > adayTepe) adayTepe = titresim;
    if (alarm && titresim > olayTepe) olayTepe = titresim;
  } else {
    puan = max(puan - 5, 0);   // sallanirken arada esigin altina dusmesi puani silmez
  }
  if (alarm || puan > 0) {  // olayin yonu ve en yuksek ivmesi (PGA)
    Exx += dx * dx; Eyy += dy * dy; Ezz += dz * dz; Exy += dx * dy;
    if (anlik > adayPga) adayPga = anlik;
    if (alarm) olayPga = adayPga;
  }

  // 1) DEPREM: sarsinti ~0.35 sn surerse alarm baslar (ses + hizli yanip sonen isik)
  if (!alarm && puan >= TETIK_PUAN) {
    alarm = true;
    susturuldu = false;
    uyari = false;
    simOlay = (int32_t)(simBitis - simdi) > 0;
    olayTepe = adayTepe;
    olayPga = adayPga;
    olayKaydet(5, adayBas, 0, olayPga, titresim, 0, 0, 0);
    Serial.printf("# DEPREM ALGILANDI! Siddet %.3f g\n", titresim);
  }
  // 2) SARSINTI DURDU: 1 sn esik asilmazsa ses kesilir, isik yanip sonmeye devam eder
  if (alarm && simdi - sonSarsinti > SES_BIRAKMA_MS) {
    alarm = false;
    puan = 0;
    float w = 0.5f * atan2f(2 * Exy, Exx - Eyy) * 57.2958f;
    if (w < 0) w += 180;
    float top = Exx + Eyy + Ezz;
    float frek = frekSay ? frekToplam / frekSay : titresimHz;
    olayKaydet(0, sonSarsinti, sonSarsinti - adayBas, olayPga, olayTepe, w, frek, top > 0 ? Ezz / top * 100 : 0);
    Serial.printf("# Sarsinti durdu. Sure %.1f sn, en yuksek ivme %.3f g, yon %.0f derece, %.1f Hz\n",
                  (sonSarsinti - adayBas) / 1000.0, olayPga, w, frek);
    uyari = true;
    uyariBas = simdi;
  }
  // 3) SAKIN: uyari isigi suresi dolunca (0 = butona basana kadar yanar)
  if (uyari && alarmSureSn > 0 && simdi - uyariBas > alarmSureSn * 1000UL) {
    uyari = false;
    olayKaydet(6, simdi, 0, 0, 0, 0, 0, 0);
  }
  if (alarm) {
    float oran = siddetTepe / esik;
    seviye = oran < 3 ? 1 : (oran < 6 ? 2 : 3);
  } else {
    seviye = 0;
  }
}

// ---------------- JSON (web sayfasi ve USB grafigi ayni veriyi kullanir) ----------------
void hizliJson(String &j) {  // sik degisenler
  j += F("\"e\":"); j += String(esik, 4);
  j += F(",\"a\":"); j += alarm ? 1 : 0;
  j += F(",\"m\":"); j += susturuldu ? 1 : 0;
  j += F(",\"sv\":"); j += (int)seviye;
  j += F(",\"k\":"); j += kalibreKalan > 0 ? 1 : 0;
  j += F(",\"st\":"); j += kalibreKalan > 0 ? 3 : (alarm ? 1 : (uyari ? 2 : 0));  // 0 sakin, 1 deprem, 2 isik, 3 kalibre
  int uk = -1;
  if (uyari && alarmSureSn > 0) {
    long kalan = (long)alarmSureSn * 1000L - (long)(millis() - uyariBas);
    uk = kalan > 0 ? (int)(kalan / 1000) + 1 : 0;
  }
  j += F(",\"u\":"); j += uyari ? 1 : 0;
  j += F(",\"uk\":"); j += uk;
  j += F(",\"ad\":"); j += alarm ? millis() - adayBas : 0UL;
  j += F(",\"sc\":"); j += (alarm && !susturuldu) ? 1 : 0;
  j += F(",\"sim\":"); j += (int32_t)(simBitis - millis()) > 0 ? 1 : 0;
  j += F(",\"n\":"); j += olaySay;
  j += F(",\"bid\":"); j += bootId;
  j += F(",\"t\":"); j += String(olayTepe, 4);
  j += F(",\"p\":"); j += String(olayPga, 4);
  j += F(",\"w\":"); j += String(yonAci, 1);
  j += F(",\"wp\":"); j += String(sqrtf(Sxx + Syy), 4);
  j += F(",\"dz\":"); j += (int)lroundf(dikeyPay);
}

void yavasJson(String &j, bool olaylarla) {  // saniyede bir degisenler
  j += F("\"tc\":"); j += String(sicaklik, 1);
  j += F(",\"px\":"); j += String(egimX, 1);
  j += F(",\"py\":"); j += String(egimY, 1);
  j += F(",\"eg\":"); j += String(egim, 1);
  j += F(",\"egik\":"); j += egik ? 1 : 0;
  j += F(",\"r\":"); j += String(donme, 2);
  j += F(",\"f\":"); j += String(titresimHz, 1);
  j += F(",\"who\":"); j += (int)mpuKimlik;
  j += F(",\"ut\":"); j += millis();
  j += F(",\"heap\":"); j += ESP.getFreeHeap();
  j += F(",\"ap\":"); j += (int)WiFi.softAPgetStationNum();   // "Deprem" agina bagli cihaz sayisi
  j += F(",\"stb\":"); j += (int)staDurum;                      // ev WiFi'si: 0 yok, 1 baglaniyor, 2 bagli
  j += F(",\"sta\":\""); jsonYazi(j, evAg.imza == WIFI_IMZA ? evAg.ssid : ""); j += '"';
  j += F(",\"sip\":\""); j += staDurum == 2 ? WiFi.localIP().toString() : String("-"); j += '"';
  j += F(",\"tg\":"); j += (int)tgDurum;                        // Telegram: 0 kapali .. 3 hazir (bkz. tgDurum)
  j += F(",\"tgb\":\""); jsonYazi(j, tgBotAdi.c_str()); j += '"';
  j += F(",\"bl\":"); j += (int)blDurum;                        // Blynk: 0 kapali .. 3 bagli, 4 anahtar hatali
  j += F(",\"ts\":"); j += (int)tsDurum;                        // ThingSpeak: 0 kapali .. 2 calisiyor
  j += F(",\"tsk\":"); j += tsKayit;                            // ThingSpeak'teki son kayit no
  j += F(",\"ss\":"); j += sarsintiSay;                         // toplam sarsinti sayisi
  j += F(",\"ok\":"); j += okumaSay;                            // acilistan beri sensor okuma sayisi
  j += F(",\"ip\":\""); j += WiFi.softAPIP().toString(); j += '"';
  j += F(",\"ses\":"); j += (int)sesTipi;
  j += F(",\"d\":"); j += (int)alarmSureSn;
  j += F(",\"sl\":"); j += (int)sesSeviye;
  j += F(",\"n\":"); j += olaySay;
  j += F(",\"bid\":"); j += bootId;
  if (olaylarla) { j += ','; olaylarJson(j, 0); }
}

void diziEkle(String &j, const char *ad, const int16_t *t, uint32_t son) {
  j += F(",\""); j += ad; j += F("\":[");
  for (uint32_t i = son + 1; i <= sira; i++) {
    if (i > son + 1) j += ',';
    j += (int)t[i % TAMPON];
  }
  j += ']';
}

void veriJson(String &j, uint32_t son) {  // grafik verisi: son'dan sonraki ornekler
  if (son > sira) son = 0;                       // kart yeniden basladiysa
  if (sira - son > TAMPON) son = sira - TAMPON;  // tampondan eskisi yok
  j += F("{\"s\":"); j += sira;
  j += F(",\"v\":[");
  for (uint32_t i = son + 1; i <= sira; i++) {
    if (i > son + 1) j += ',';
    j += String(tampon[i % TAMPON], 4);
  }
  j += ']';
  diziEkle(j, "x", tx, son);
  diziEkle(j, "y", ty, son);
  diziEkle(j, "z", tz, son);
  j += ',';
  hizliJson(j);
  j += F(",\"ses\":"); j += (int)sesTipi;
  j += F(",\"d\":"); j += (int)alarmSureSn;
  j += F(",\"sl\":"); j += (int)sesSeviye;
  j += F(",\"ag\":\"WiFi · "); j += AG_ADI; j += F(" ağı\"}");
}

// ---------------- Web sunucu ----------------
void jsonYanit(const String &j) {
  sunucu.sendHeader(F("Cache-Control"), F("no-store"));
  sunucu.send(200, "application/json", j);
}

void veriGonder() {
  uint32_t son = sunucu.hasArg("son") ? strtoul(sunucu.arg("son").c_str(), nullptr, 10) : 0;
  String j;
  j.reserve(2400);
  veriJson(j, son);
  jsonYanit(j);
}

void durumGonder() {
  String j;
  j.reserve(1600);
  j += '{';
  yavasJson(j, true);
  j += '}';
  jsonYanit(j);
}

void sunucuBaslat() {
  sunucu.on("/", []() { sunucu.send_P(200, "text/html; charset=utf-8", SAYFA); });
  sunucu.on("/veri", veriGonder);
  sunucu.on("/durum", durumGonder);
  sunucu.on("/ayar", []() {
    if (sunucu.hasArg("esik")) esikAyarla(sunucu.arg("esik").toFloat());
    if (sunucu.hasArg("ses")) sesAyarla(sunucu.arg("ses").toInt());
    if (sunucu.hasArg("sure")) sureAyarla(sunucu.arg("sure").toInt());
    if (sunucu.hasArg("seviye")) sesSeviyeAyarla(sunucu.arg("seviye").toInt());
    sunucu.send(200, "text/plain", "ok");
  });
  sunucu.on("/wifi", []() {   // ssid + sifre: kaydet ve baglan; ssid bos: unut
    evAgKaydet(sunucu.arg("ssid"), sunucu.arg("sifre"));
    sunucu.send(200, "text/plain", "ok");
  });
  sunucu.on("/telegram", []() {  // token: bot anahtarini kaydet; bos: Telegram'i kapat
    tgAyarla(sunucu.arg("token"));
    sunucu.send(200, "text/plain", "ok");
  });
  sunucu.on("/bulut", []() {  // blynk / ts: anahtari kaydet; bos: o servisi kapat
    if (sunucu.hasArg("blynk")) blynkAyarla(sunucu.arg("blynk"));
    if (sunucu.hasArg("ts")) tsAyarla(sunucu.arg("ts"));
    sunucu.send(200, "text/plain", "ok");
  });
  sunucu.on("/tara", []() {
    String j;
    j.reserve(900);
    taramaJson(j);
    jsonYanit(j);
  });
  sunucu.on("/sustur", []() { susturVeyaKapat(); sunucu.send(200, "text/plain", "ok"); });
  sunucu.on("/test", []() { testBitis = millis() + 2500; sunucu.send(200, "text/plain", "ok"); });
  sunucu.on("/kalibre", []() { kalibreBaslat(); sunucu.send(200, "text/plain", "ok"); });
  sunucu.on("/sim", []() {
    simBaslat(sunucu.hasArg("sn") ? sunucu.arg("sn").toInt() : 8);
    sunucu.send(200, "text/plain", "ok");
  });
  sunucu.on("/olaylar", []() {
    uint32_t son = sunucu.hasArg("son") ? strtoul(sunucu.arg("son").c_str(), nullptr, 10) : 0;
    String j;
    j.reserve(3800);
    j += F("{\"bid\":"); j += bootId;
    j += F(",\"ut\":"); j += millis();
    j += ',';
    olaylarJson(j, son);
    j += '}';
    jsonYanit(j);
  });
  // Bilinmeyen her adres (Windows/Android/Linux'un "internet var mi" denetimi dahil) sayfaya yonlenir:
  // boylece aga baglaninca isletim sistemi sayfayi kendiliginden acar
  sunucu.onNotFound([]() {
    sunucu.sendHeader(F("Location"), String(F("http://")) + sunucu.client().localIP().toString() + '/');
    sunucu.sendHeader(F("Cache-Control"), F("no-store"));
    sunucu.send(302, "text/plain", "");
  });
  sunucu.begin();
  MDNS.begin("deprem");
  MDNS.addService("http", "tcp", 80);
  sunucuAcik = true;
}

// JSON icine yazi koyarken tirnak ve ters bolu kacirilir
void jsonYazi(String &j, const char *y) {
  for (; *y; y++) {
    if (*y == '"' || *y == '\\') j += '\\';
    if (*y == '\n') j += F("\\n");
    else if ((uint8_t)*y >= 0x20) j += *y;
  }
}

// Kayitli ev/okul WiFi'sine baglanmayi dene (20 sn icinde olmazsa vazgecer, "Deprem" agi bozulmasin)
void evAgaBaglan() {
  if (evAg.imza != WIFI_IMZA || !evAg.ssid[0]) { staDurum = 0; return; }
  WiFi.setAutoReconnect(true);
  WiFi.begin(evAg.ssid, evAg.sifre);
  staDurum = 1;
  staBas = millis();
  Serial.printf("# WiFi agina baglaniliyor: %s\n", evAg.ssid);
}

void evAgKaydet(const String &ssid, const String &sifre) {
  memset(&evAg, 0, sizeof(evAg));
  if (ssid.length()) {
    evAg.imza = WIFI_IMZA;
    ssid.substring(0, 32).toCharArray(evAg.ssid, sizeof(evAg.ssid));
    sifre.substring(0, 64).toCharArray(evAg.sifre, sizeof(evAg.sifre));
  }
  EEPROM.put(WIFI_ADRES, evAg);
  EEPROM.commit();
  WiFi.disconnect();                   // (persistent kapali: flash'taki bir sey silinmez)
  if (ssid.length()) evAgaBaglan();
  else { staDurum = 0; Serial.println(F("# Kayitli WiFi unutuldu")); }
}

// Cevredeki WiFi aglari (tarama arka planda; ilk cagri baslatir, sonraki cagri listeyi verir)
void taramaJson(String &j) {
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING || n == WIFI_SCAN_FAILED) {
    if (n == WIFI_SCAN_FAILED) WiFi.scanNetworks(true);
    j += F("{\"tariyor\":1}");
    return;
  }
  j += F("{\"aglar\":[");
  int yazilan = 0;
  for (int i = 0; i < n && yazilan < 15; i++) {
    String ad = WiFi.SSID(i);
    if (!ad.length()) continue;
    bool tekrar = false;
    for (int k = 0; k < i; k++) if (WiFi.SSID(k) == ad) { tekrar = true; break; }
    if (tekrar) continue;
    if (yazilan++) j += ',';
    j += F("{\"ad\":\""); jsonYazi(j, ad.c_str());
    j += F("\",\"g\":"); j += WiFi.RSSI(i);
    j += F(",\"k\":"); j += WiFi.encryptionType(i) == ENC_TYPE_NONE ? 0 : 1;
    j += '}';
  }
  j += F("]}");
  WiFi.scanDelete();                   // bir sonraki istek yeniden tarar
}

void wifiBaslat() {
  WiFi.persistent(false);              // flash'a yazmasin
  WiFi.mode(WIFI_AP_STA);              // kendi agi + (varsa) kayitli ev/okul WiFi'si
  WiFi.softAPConfig(AP_IP, AP_IP, IPAddress(255, 255, 255, 0));
  WiFi.softAP(AG_ADI, nullptr, 6, 0, 8);  // sifresiz, kanal 6, en cok 8 cihaz
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", AP_IP);           // deprem, deprem.local, ne yazilirsa -> 192.168.4.1
  sunucuBaslat();
  EEPROM.get(WIFI_ADRES, evAg);
  if (evAg.imza != WIFI_IMZA) memset(&evAg, 0, sizeof(evAg));
  evAg.ssid[32] = 0; evAg.sifre[64] = 0;
  EEPROM.get(TG_ADRES, tg);
  if (tg.imza != TG_IMZA) memset(&tg, 0, sizeof(tg));
  tg.token[63] = 0;
  tgDurum = tg.token[0] ? 1 : 0;
  EEPROM.get(BULUT_ADRES, bulut);
  if (bulut.imza != BULUT_IMZA) memset(&bulut, 0, sizeof(bulut));
  bulut.blynk[35] = 0; bulut.ts[19] = 0;
  Sayac sy;
  EEPROM.get(SAYAC_ADRES, sy);
  sarsintiSay = sy.imza == SAYAC_IMZA ? sy.sarsinti : 0;
  evAgaBaglan();
  Serial.printf("# WiFi agi: '%s' (sifresiz). Baglanin, sayfa acilir. Adres: http://%s/  ya da  http://deprem.local/\n",
                AG_ADI, WiFi.softAPIP().toString().c_str());
}

void wifiDongu() {
  dns.processNextRequest();
  sunucu.handleClient();
  MDNS.update();
  static uint32_t sonBak = 0;          // yeni cihaz baglaninca gunluge yaz
  if (millis() - sonBak >= 500) {
    sonBak = millis();
    uint8_t n = WiFi.softAPgetStationNum();
    if (n > sonCihazSay) olayKaydet(8, millis(), n, 0, 0, 0, 0, 0);
    sonCihazSay = n;

    // Ev/okul WiFi'si durumu
    bool bagli = WiFi.status() == WL_CONNECTED;
    if (staDurum == 1 && bagli) {
      staDurum = 2;
      MDNS.end();                      // yeni agda da "deprem.local" duyurulsun
      MDNS.begin("deprem");
      MDNS.addService("http", "tcp", 80);
      olayKaydet(9, millis(), 0, 0, 0, 0, 0, 0);
      configTime(3 * 3600, 0, "pool.ntp.org", "time.google.com");  // Turkiye saati (Telegram mesajlari icin)
      Serial.printf("# WiFi bagli: %s  ->  http://deprem.local/  (http://%s/)\n", evAg.ssid, WiFi.localIP().toString().c_str());
    } else if (staDurum == 1 && millis() - staBas > 20000) {
      WiFi.setAutoReconnect(false);    // ag yok / sifre yanlis: vazgec (surekli denemek "Deprem" agini bozar)
      WiFi.disconnect();
      staDurum = 0;
      Serial.printf("# WiFi'ye baglanilamadi: %s (sifre ya da ag adi yanlis olabilir)\n", evAg.ssid);
    } else if (staDurum == 2) {
      if (bagli) staKopma = 0;
      else if (!staKopma) staKopma = millis();
      else if (millis() - staKopma > 30000) {  // 30 sn'dir kopuk: vazgec
        WiFi.setAutoReconnect(false);
        WiFi.disconnect();
        staDurum = 0;
        staKopma = 0;
        Serial.println(F("# WiFi baglantisi koptu"));
      }
    }
  }
}

// ---------------- Telegram botu (istege bagli; kart internete bagliyken calisir) ----------------
// Kurulum: Telegram'da @BotFather'a /newbot yazin, verdigi anahtari (token) sayfadaki "Telegram" kutusuna
// yapistirin, sonra kendi botunuza /start yazin. Anahtar sadece kartin hafizasinda durur, kodda yoktur.

const char *const MMI_ROMA[] = {"", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X"};
const char *const MMI_AD[] = {"", "Hissedilmez", "Çok zayıf", "Zayıf", "Hafif", "Orta", "Kuvvetli",
                              "Çok kuvvetli", "Ağır", "Şiddetli", "Çok şiddetli"};
int mmiHesap(float g) {  // en yuksek ivmeden tahmini Mercalli siddeti (Wald 1999)
  float a = g * 980.665f;
  if (a <= 0) return 1;
  float m = 3.66f * log10f(a) - 1.66f;
  if (m < 5) m = 2.20f * log10f(a) + 1.0f;
  return constrain((int)lroundf(m), 1, 10);
}
const char *yonYazi(float w) {
  w = fmodf(fmodf(w, 180) + 180, 180);
  return (w < 22.5f || w >= 157.5f) ? "X ekseni boyunca" : w < 67.5f ? "çapraz (+X/+Y)" : w < 112.5f ? "Y ekseni boyunca" : "çapraz (-X/+Y)";
}
String sayiYazi(int64_t s) {  // int64 -> yazi
  char b[24];
  int i = 23;
  b[i] = 0;
  bool eksi = s < 0;
  uint64_t u = eksi ? (uint64_t)(-s) : (uint64_t)s;
  do { b[--i] = '0' + u % 10; u /= 10; } while (u);
  if (eksi) b[--i] = '-';
  return String(b + i);
}
String saatYazi() {
  time_t t = time(nullptr);
  if (t < 1700000000) return String();  // saat henuz alinmadi
  char b[24];
  strftime(b, sizeof(b), "%d.%m.%Y %H:%M:%S", localtime(&t));
  return String(F("Saat: ")) + b + '\n';
}
String sureYazi(uint32_t sn) {
  if (sn < 60) return String(sn) + F(" sn");
  if (sn < 3600) return String(sn / 60) + F(" dk");
  return String(sn / 3600) + F(" sa ") + String(sn / 60 % 60) + F(" dk");
}

void tgYaz(const String &m) {  // mesaji kuyruga koy (gonderme tgDongu'de, ses/isik akisi bozulmasin)
  if (!tg.token[0] || !tg.sohbet) return;
  if (tgKuyrukSay == TG_KUYRUK) {
    for (int i = 1; i < TG_KUYRUK; i++) tgKuyruk[i - 1] = tgKuyruk[i];
    tgKuyrukSay = TG_KUYRUK - 1;
  }
  tgKuyruk[tgKuyrukSay++] = m;
}
void tgYazTablo(const String &m) { tgYaz(String('\x01') + m); }  // HTML: <pre> ile hizali tablo

void urlEkle(String &u, const char *s) {  // adrese yazi ekle (%XX kodlamasi)
  static const char hx[] = "0123456789ABCDEF";
  for (; *s; s++) {
    uint8_t c = *s;
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') u += (char)c;
    else { u += '%'; u += hx[c >> 4]; u += hx[c & 15]; }
  }
}

// Titresim grafigi: resmi QuickChart.io cizer, Telegram resmi bu adresten kendisi indirir (karta yuk binmez)
void tgGrafik(uint32_t sureMs, const String &baslik) {  // son sureMs'nin grafigi
  uint32_t n32 = min((uint32_t)IZ_MAX, min(izSay, sureMs / 100 + 1));
  int n = (int)n32;
  if (n < 2) return;
  int grup = (n + 59) / 60;            // en fazla 60 nokta
  String veri, etiket, esikV;
  int nokta = 0;
  int esikMg = (int)(esik * 1000 + 0.5f);
  for (int i = 0; i < n; i += grup) {
    uint16_t m = 0;
    for (int k = i; k < min(n, i + grup); k++) m = max(m, iz[(izSay - n + k) % IZ_MAX]);
    if (nokta++) { veri += ','; etiket += ','; esikV += ','; }
    veri += (int)m;
    etiket += String(i / 10.0f, 1);
    esikV += esikMg;
  }
  String c = F("{type:'line',data:{labels:[");
  c += etiket;
  c += F("],datasets:[{label:'Titreşim (mg)',data:[");
  c += veri;
  c += F("],borderColor:'#d32f2f',backgroundColor:'rgba(211,47,47,0.25)',pointRadius:0,borderWidth:2},{label:'Alarm eşiği',data:[");
  c += esikV;
  c += F("],borderColor:'#f9a825',borderDash:[6,4],fill:false,pointRadius:0,borderWidth:2}]},options:{title:{display:true,text:'");
  c += baslik;
  c += F("'},scales:{xAxes:[{scaleLabel:{display:true,labelString:'saniye'}}],yAxes:[{ticks:{beginAtZero:true},scaleLabel:{display:true,labelString:'mg'}}]}}}");
  String u = F("https://quickchart.io/chart?w=640&h=320&bkg=white&c=");
  urlEkle(u, c.c_str());
  tgYaz(String('\x02') + u + '\x03' + baslik);
}

String olayZaman(const Olay &o) {  // olay ne zaman oldu: saat biliniyorsa SS:DD, yoksa "x dk once"
  uint32_t once = (millis() - o.bas) / 1000;
  time_t t = time(nullptr);
  if (t > 1700000000) {
    time_t ot = t - once;
    char b[8];
    strftime(b, sizeof(b), "%H:%M", localtime(&ot));
    return String(b);
  }
  return sureYazi(once) + F(" önce");
}

void tgOlay(const Olay &o) {
  String m;
  if (o.sim) m += F("🧪 Simülasyon\n");
  if (o.tur == 5) {
    m += F("🚨 DEPREM ALGILANDI!\nBaşlangıç ivmesi: "); m += String(o.pga, 3); m += F(" g\n");
    m += saatYazi();
    m += F("Alarmı susturmak için: /sustur");
  } else if (o.tur == 0) {           // rapor tablosu + titresim grafigi
    int s = mmiHesap(o.pga);
    m += F("✅ <b>Sarsıntı durdu</b>\n<pre>");
    m += F("Süre       "); m += String(o.sure / 1000.0f, 1); m += F(" sn\n");
    m += F("En yüksek  "); m += String(o.pga, 3); m += F(" g\n");
    m += F("Şiddet     MMI "); m += MMI_ROMA[s]; m += F(" ("); m += MMI_AD[s]; m += F(")\n");
    m += F("Yön        "); m += yonYazi(o.yon); m += '\n';
    if (o.frek > 0) { m += F("Frekans    "); m += String(o.frek, 1); m += F(" Hz\n"); }
    m += F("Dikey pay  %"); m += String(o.dikey, 0); m += F("</pre>\n");
    m += saatYazi();
    if (alarmSureSn) { m += F("Uyarı ışığı "); m += alarmSureSn; m += F(" sn yanacak."); }
    else m += F("Uyarı ışığı butona basılana kadar yanacak.");
    tgYazTablo(m);
    tgGrafik(o.sure + 1500, String(F("Sarsıntı #")) + (unsigned long)o.no + F(": en yüksek ") + String(o.pga, 3) + F(" g"));
    return;
  } else if (o.tur == 1) {
    m += F("⚠️ Cihaz düşüyor olabilir (serbest düşüş).");
  } else {
    return;
  }
  tgYaz(m);
}

void tgKaydet() {
  EEPROM.put(TG_ADRES, tg);
  EEPROM.commit();
}

void tgAyarla(const String &anahtar) {
  String t = anahtar;
  t.trim();
  memset(&tg, 0, sizeof(tg));
  if (t.length()) {
    tg.imza = TG_IMZA;
    t.substring(0, 63).toCharArray(tg.token, sizeof(tg.token));
  }
  tgKaydet();
  tgIstemci.stop();
  tgTanindi = false;
  tgSelam = true;                      // yeni anahtarda "calisiyorum" yerine /start karsilamasi gider
  tgBotAdi = "";
  tgOfset = 0;
  tgKuyrukSay = 0;
  tgHataSay = 0;
  tgDurum = tg.token[0] ? 1 : 0;
  Serial.println(tg.token[0] ? F("# Telegram anahtari kaydedildi") : F("# Telegram kapatildi"));
}

// Telegram'a istek: basariliysa yanit, degilse bos. Baglanti acik tutulur (her istekte yeniden el sikismasin).
String tgIstek(const String &yontem, const String &govde) {
  if (!tgIstemciHazir) {
    tgIstemci.setInsecure();           // sertifika denetimi yok (okul projesi)
    if (BearSSL::WiFiClientSecure::probeMaxFragmentLength("api.telegram.org", 443, 1024)) tgIstemci.setBufferSizes(1024, 1024);
    tgIstemciHazir = true;
  }
  uint32_t t0 = millis();
  String url = F("https://api.telegram.org/bot");
  url += tg.token;
  url += '/';
  url += yontem;
  String yanit;
  int kod = -1;
  tgHttp.setReuse(true);
  tgHttp.setTimeout(yontem.startsWith(F("sendPhoto")) ? 12000 : 5000);  // resmi Telegram once indirir
  if (tgHttp.begin(tgIstemci, url)) {
    if (govde.length()) {
      tgHttp.addHeader(F("Content-Type"), F("application/json"));
      kod = tgHttp.POST(govde);
    } else {
      kod = tgHttp.GET();
    }
    if (kod == 200) yanit = tgHttp.getString();
    else if (kod > 0) tgHttp.getString();   // govdeyi oku, baglanti tekrar kullanilabilsin
    tgHttp.end();
  }
  if (ESP.getFreeHeap() < 9000) tgIstemci.stop();  // bellek azsa baglantiyi birak
  tgSonKod = kod;
  if (kod == 200) {
    tgHataSay = 0;
    if (tgTanindi) tgDurum = tg.sohbet ? 3 : 2;
  } else if (kod == 400) {             // istek reddedildi (or. grafik indirilemedi): mesaj atlanir
    Serial.println(F("# Telegram istegi reddedildi (400)"));
  } else if (kod == 401 || kod == 404) {
    tgDurum = 4;
    Serial.println(F("# Telegram: bot anahtari gecersiz"));
  } else {
    tgDurum = 5;
    tgHataZamani = millis();
    if (tgHataSay < 4) tgHataSay++;
    tgIstemci.stop();
    Serial.printf("# Telegram'a ulasilamadi (%d)\n", kod);
  }
  if (millis() - t0 > 1500) Serial.printf("# Telegram istegi %lu ms surdu\n", (unsigned long)(millis() - t0));
  return yanit;
}

int64_t jsonSayi(const String &j, const char *anahtar) {
  int i = j.indexOf(anahtar);
  return i < 0 ? 0 : strtoll(j.c_str() + i + strlen(anahtar), nullptr, 10);
}
String jsonMetin(const String &j, const char *anahtar) {
  int i = j.indexOf(anahtar);
  if (i < 0) return String();
  i += strlen(anahtar);
  int k = i;
  while (k < (int)j.length() && j[k] != '"') k += j[k] == '\\' ? 2 : 1;
  return j.substring(i, k);
}

const char TG_YARDIM[] PROGMEM = "/durum - sistemin durumu (tablo)\n/gecmis - son sarsıntılar (tablo)\n/grafik - son 15 sn titreşim grafiği\n/sustur - alarmı sustur / ışığı kapat\n/test - sesi dene\n/sim - deprem simülasyonu";

void tgYokla() {  // bota gelen mesajlari oku (komutlar)
  String y = tgIstek(String(F("getUpdates?limit=1&timeout=0&offset=")) + sayiYazi(tgOfset), String());
  if (y.indexOf(F("\"update_id\":")) < 0) return;
  tgOfset = jsonSayi(y, "\"update_id\":") + 1;
  int64_t sohbet = jsonSayi(y, "\"chat\":{\"id\":");
  String metin = jsonMetin(y, "\"text\":\"");
  int at = metin.indexOf('@');
  if (at > 0) metin = metin.substring(0, at);  // /durum@botadi
  metin.trim();
  metin.toLowerCase();
  if (!tg.sohbet) {                    // ilk /start yazan kisi botun sahibi olur
    if (sohbet && metin.startsWith(F("/start"))) {
      tg.sohbet = sohbet;
      tgKaydet();
      tgDurum = 3;
      tgYaz(String(F("✅ Deprem dedektörü bağlandı! Deprem olunca buraya yazacağım.\n\n")) + FPSTR(TG_YARDIM));
      olayKaydet(10, millis(), 0, 0, 0, 0, 0, 0);
      Serial.println(F("# Telegram baglandi"));
    }
    return;
  }
  if (sohbet != tg.sohbet) return;     // baska birinden gelen komutu yok say
  if (metin.startsWith(F("/sustur"))) {
    if (alarm && !susturuldu) { susturVeyaKapat(); tgYaz(F("🔇 Alarm susturuldu. Işık yanıp sönmeye devam ediyor.")); }
    else if (uyari) { susturVeyaKapat(); tgYaz(F("💡 Uyarı ışığı kapatıldı. Sistem normal.")); }
    else tgYaz(F("Şu an çalan bir alarm yok."));
  } else if (metin.startsWith(F("/test"))) {
    testBitis = millis() + 2500;
    tgYaz(F("🔊 Ses deneniyor."));
  } else if (metin.startsWith(F("/sim"))) {
    simBaslat(8);
    tgYaz(F("🧪 8 saniyelik deprem simülasyonu başladı."));
  } else if (metin.startsWith(F("/durum"))) {
    String m = F("📊 <b>Durum</b>\n<pre>");
    m += F("Durum      "); m += alarm ? F("DEPREM SÜRÜYOR") : uyari ? F("sarsıntı durdu, ışık yanıyor") : F("sakin"); m += '\n';
    m += F("Titreşim   "); m += String(titresim, 3); m += F(" g\n");
    m += F("Eşik       "); m += String(esik, 3); m += F(" g\n");
    m += F("Sıcaklık   "); m += String(sicaklik, 1); m += F(" °C\n");
    m += F("Sarsıntı   "); m += sarsintiSay; m += F(" kez (toplam)\n");
    m += F("Çalışma    "); m += sureYazi(millis() / 1000); m += F("</pre>\n");
    m += F("Sayfa: http://deprem.local/ ("); m += WiFi.localIP().toString(); m += ')';
    tgYazTablo(m);
  } else if (metin.startsWith(F("/gecmis"))) {
    String m = F("📋 <b>Son sarsıntılar</b>\n<pre>No  Ne zaman   Süre   g      MMI\n");
    int ilk = max(1, olaySay - OLAY_MAX + 1), yazilan = 0;
    for (int no = olaySay; no >= ilk && yazilan < 8; no--) {
      const Olay &o = olaylar[(no - 1) % OLAY_MAX];
      if (o.tur != 0) continue;
      yazilan++;
      char b[72];
      snprintf(b, sizeof(b), "%-3u %-10s %4.1fs %5.3f %s%s\n", (unsigned)o.no, olayZaman(o).c_str(),
               o.sure / 1000.0f, o.pga, MMI_ROMA[mmiHesap(o.pga)], o.sim ? " sim" : "");
      m += b;
    }
    if (!yazilan) m += F("(henüz sarsıntı yok)\n");
    m += F("</pre>");
    tgYazTablo(m);
  } else if (metin.startsWith(F("/grafik"))) {
    if (izSay < 2) tgYaz(F("Henüz yeterli veri yok."));
    else tgGrafik(15000, String(F("Son 15 saniye (şu an ")) + String(titresim, 3) + F(" g)"));
  } else {
    tgYaz(String(F("Komutlar:\n")) + FPSTR(TG_YARDIM));
  }
}

void tgDongu() {
  if (!tg.token[0]) { tgDurum = 0; return; }
  if (tgDurum == 4) return;            // anahtar gecersiz: yenisi girilene kadar dur
  if (staDurum != 2) { tgDurum = 1; return; }  // internet yok
  uint32_t simdi = millis();
  if (tgHataSay && simdi - tgHataZamani < (10000UL << (tgHataSay - 1))) return;  // hatadan sonra 10, 20, 40, 80 sn bekle
  if (!tgTanindi) {                    // anahtar dogru mu, botun adi ne?
    String y = tgIstek(F("getMe"), String());
    if (!y.length()) return;
    tgBotAdi = jsonMetin(y, "\"username\":\"");
    tgTanindi = true;
    tgDurum = tg.sohbet ? 3 : 2;
    if (tg.sohbet && !tgSelam) { tgSelam = true; tgYaz(F("🟢 Deprem dedektörü çalışıyor. Deprem olunca buraya yazacağım.")); }
    return;
  }
  if (tg.sohbet && tgKuyrukSay) {      // sirada mesaj var: gonder
    const String &q = tgKuyruk[0];
    String g = F("{\"chat_id\":");
    g += sayiYazi(tg.sohbet);
    String yontem;
    if (q[0] == '\x02') {               // grafik resmi
      int ay = q.indexOf('\x03');
      g += F(",\"photo\":\"");
      jsonYazi(g, q.substring(1, ay).c_str());
      g += F("\",\"caption\":\"");
      jsonYazi(g, q.substring(ay + 1).c_str());
      g += '"';
      yontem = F("sendPhoto");
    } else {                           // yazi (\x01 ile baslarsa HTML tablo)
      bool html = q[0] == '\x01';
      g += F(",\"text\":\"");
      jsonYazi(g, q.c_str() + (html ? 1 : 0));
      g += '"';
      if (html) g += F(",\"parse_mode\":\"HTML\"");
      yontem = F("sendMessage");
    }
    g += '}';
    if (tgIstek(yontem, g).length() || tgSonKod == 400) {
      for (int i = 1; i < tgKuyrukSay; i++) tgKuyruk[i - 1] = tgKuyruk[i];
      tgKuyrukSay--;
    }
    return;
  }
  uint32_t aralik = !tg.sohbet ? 3000 : (alarm || uyari ? 4000 : 10000);
  if (simdi - tgSonYoklama >= aralik) {
    tgSonYoklama = simdi;
    tgYokla();
  }
}

// ---------------- Bulut: Blynk (telefon uygulamasi) + ThingSpeak (veritabani) ----------------
void bulutKaydet() {
  bulut.imza = BULUT_IMZA;
  EEPROM.put(BULUT_ADRES, bulut);
  EEPROM.commit();
}

void blynkAyarla(const String &anahtar) {
  String t = anahtar;
  t.trim();
  memset(bulut.blynk, 0, sizeof(bulut.blynk));
  t.substring(0, 35).toCharArray(bulut.blynk, sizeof(bulut.blynk));
  bulutKaydet();
  if (blBasladi) Blynk.disconnect();
  blBasladi = false;
  blHata = 0;
  blDurum = bulut.blynk[0] ? 1 : 0;
  Serial.println(bulut.blynk[0] ? F("# Blynk anahtari kaydedildi") : F("# Blynk kapatildi"));
}

void tsAyarla(const String &anahtar) {
  String t = anahtar;
  t.trim();
  memset(bulut.ts, 0, sizeof(bulut.ts));
  t.substring(0, 19).toCharArray(bulut.ts, sizeof(bulut.ts));
  bulutKaydet();
  tsSon = millis() - 50000;            // ~10 sn sonra ilk kayit
  tsDurum = bulut.ts[0] ? 1 : 0;
  Serial.println(bulut.ts[0] ? F("# ThingSpeak anahtari kaydedildi") : F("# ThingSpeak kapatildi"));
}

// Olaylar: deprem basinda uygulamaya bildirim, bitince sayac + ozet (Blynk zaman cizelgesi ve ThingSpeak)
void bulutOlay(const Olay &o) {
  if (o.tur == 0 && !o.sim) {
    sarsintiSay++;
    Sayac sy{SAYAC_IMZA, sarsintiSay};
    EEPROM.put(SAYAC_ADRES, sy);
    EEPROM.commit();
  }
  if (o.tur == 0 && !o.sim) {          // veritabanina yalniz gercek sarsintilar
    tsOlayBekliyor = true;
    tsOlayPga = o.pga;
  }
  if (!Blynk.connected()) return;
  if (o.tur == 5) {
    String d = o.sim ? F("Simülasyon: ") : F("");
    d += F("Deprem algılandı! Başlangıç ivmesi "); d += String(o.pga, 3); d += F(" g");
    Blynk.logEvent("deprem", d);
  } else if (o.tur == 0) {
    int s = mmiHesap(o.pga);
    String d = o.sim ? F("Simülasyon: ") : F("");
    d += F("Sarsıntı #"); d += sarsintiSay; d += F(": "); d += String(o.sure / 1000.0f, 1);
    d += F(" sn, en yüksek "); d += String(o.pga, 3); d += F(" g, MMI "); d += MMI_ROMA[s];
    Blynk.logEvent("sarsinti", d);
  }
}

BLYNK_CONNECTED() {                    // baglaninca guncel degerleri gonder
  blSonDurum = -1;
  blSonSay = 0xFFFFFFFF;
  blSonEsik = -1;
  Blynk.virtualWrite(V0, titresim);
  blTepe = 0;
  olayKaydet(11, millis(), 0, 0, 0, 0, 0, 0);
  Serial.println(F("# Blynk bagli"));
}
BLYNK_WRITE(V3) {                      // uygulamadaki esik kaydiricisi (set degeri)
  esikAyarla(param.asFloat());
}
BLYNK_WRITE(V4) {                      // uygulamadaki dugmeler
  int k = param.asInt();
  if (k == 1) susturVeyaKapat();
  else if (k == 2) { canliBitis = millis() + 120000; Serial.println(F("# Blynk: canli izleme 2 dk")); }
  else if (k == 3) testBitis = millis() + 2500;
}

void blynkGonder(uint32_t simdi) {
  static uint32_t sonV0 = 0;
  int st = alarm ? 1 : (uyari ? 2 : 0);
  if (st != blSonDurum) { Blynk.virtualWrite(V1, st); blSonDurum = st; }
  if (sarsintiSay != blSonSay) { Blynk.virtualWrite(V2, sarsintiSay); blSonSay = sarsintiSay; }
  if (fabsf(esik - blSonEsik) > 0.0001f) { Blynk.virtualWrite(V3, esik); blSonEsik = esik; }
  // saniyede bir yalniz deprem suresince, bittikten sonra 10 sn ve "canli izle"de (uyari isigi 10 dk yanabilir: aylik mesaj hakki biter)
  bool hizli = alarm || (uyari && simdi - uyariBas < 10000) || (int32_t)(canliBitis - simdi) > 0;
  if ((hizli && simdi - sonV0 >= 1000) || simdi - sonV0 >= 300000UL) {
    Blynk.virtualWrite(V0, blTepe);    // aradaki en yuksek titresim (kisa darbeler kaybolmasin)
    blTepe = 0;
    sonV0 = simdi;
  }
}

void blynkDongu() {
  if (!bulut.blynk[0]) { blDurum = 0; return; }
  if (staDurum != 2) { blDurum = 1; return; }  // internet yok
  uint32_t simdi = millis();
  if (!blBasladi) {
    Blynk.config(bulut.blynk, "sgp1.blynk.cloud", 80);   // hesap Singapur bolgesinde (Blynk Console altindaki "Region: SGP1")
    Blynk.connect(0);                  // beklemeden "baglaniyor" durumuna al; baglanti asagida, araliklarla denenir
    blBasladi = true;
    blDeneme = simdi - 600000UL;
  }
  if (Blynk.isTokenInvalid()) { blDurum = 4; return; }
  if (Blynk.connected()) {
    blDurum = 3;
    blHata = 0;
    Blynk.run();
    blynkGonder(simdi);
    return;
  }
  blDurum = 2;
  if (simdi - blDeneme < 4000) { Blynk.run(); return; }  // giris yaniti bekleniyor
  if (alarm) return;                   // deprem sirasinda baglanti denemesi (bekletme) yok
  if (simdi - blDeneme >= (10000UL << min<uint8_t>(blHata, 3))) {  // 10, 20, 40, 80 sn arayla dene
    blDeneme = simdi;
    if (blHata < 4) blHata++;
    uint32_t t0 = millis();
    Blynk.run();
    if (millis() - t0 > 1500) Serial.printf("# Blynk baglanma denemesi %lu ms surdu\n", (unsigned long)(millis() - t0));
  }
}

// ThingSpeak: dakikada bir ozet (en yuksek / ortalama titresim, sicaklik, durum, sayac, okuma sayisi);
// sarsinti bitince en yuksek ivme ve MMI de eklenir. Duz HTTP (TLS yok): bellek ve sure az.
void tsDongu() {
  if (!bulut.ts[0]) { tsDurum = 0; return; }
  if (staDurum != 2) { tsDurum = 1; return; }
  if (alarm) return;                   // deprem sirasinda bekletme yok; bitince gonderilir
  uint32_t simdi = millis();
  bool olay = tsOlayBekliyor && simdi - tsSon >= 16000;  // ucretsiz hesap: en az 15 sn arayla
  if (!olay && simdi - tsSon < (tsDurum >= 3 ? 120000UL : 60000UL)) return;
  tsSon = simdi;
  String u = F("http://api.thingspeak.com/update?api_key=");
  u += bulut.ts;
  u += F("&field1="); u += String(tsTepe, 4);
  u += F("&field2="); u += String(tsOrnek ? tsToplam / tsOrnek : titresim, 4);
  u += F("&field3="); u += String(sicaklik, 1);
  u += F("&field4="); u += uyari ? 2 : 0;
  u += F("&field5="); u += sarsintiSay;
  if (olay) {
    u += F("&field6="); u += String(tsOlayPga, 3);
    u += F("&field7="); u += mmiHesap(tsOlayPga);
  }
  u += F("&field8="); u += tsOrnek;
  WiFiClient c;
  HTTPClient h;
  h.setTimeout(3000);
  int kod = -1;
  String y;
  uint32_t t0 = millis();
  if (h.begin(c, u)) {
    kod = h.GET();
    if (kod > 0) y = h.getString();
    h.end();
  }
  long no = kod == 200 ? y.toInt() : 0;
  if (no > 0) {
    tsDurum = 2;
    tsKayit = no;
    tsTepe = 0; tsToplam = 0; tsOrnek = 0;
    if (olay) tsOlayBekliyor = false;
  } else {
    tsDurum = (kod == 200 || kod == 400 || kod == 401) ? 3 : 4;  // 0 yaniti: anahtar yanlis ya da cok sik
    Serial.printf("# ThingSpeak kaydi olmadi (%d)\n", kod);
  }
  if (millis() - t0 > 1500) Serial.printf("# ThingSpeak istegi %lu ms surdu\n", (unsigned long)(millis() - t0));
}

// ---------------- Seri komutlar ----------------
void jsonBas(bool olaylarla) {
  String j;
  j.reserve(olaylarla ? 3800 : 450);
  j += F("#J {");
  yavasJson(j, olaylarla);
  j += '}';
  Serial.println(j);
}

void seriKomut() {
  static String satir;
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') {
      if (satir.length()) {
        char k = satir[0];
        String deger = satir.substring(1);
        if (k == 'e') esikAyarla(deger.toFloat());
        else if (k == 'b') sesAyarla(deger.toInt());
        else if (k == 'd') sureAyarla(deger.toInt());
        else if (k == 'v') sesSeviyeAyarla(deger.toInt());
        else if (k == 's') susturVeyaKapat();
        else if (k == 't') testBitis = millis() + 2500;
        else if (k == 'c') kalibreBaslat();
        else if (k == 'x') simBaslat(deger.length() ? deger.toInt() : 8);
        else if (k == 'j') jsonBas(true);
        else if (k == 'w') { String j; j.reserve(2400); j += F("#W "); veriJson(j, 0); Serial.println(j); }
        else if (k == 'n') {  // n<ag adi><TAB><sifre>  (bos: kayitli agi unut)
          int t = deger.indexOf('\t');
          evAgKaydet(t < 0 ? deger : deger.substring(0, t), t < 0 ? String() : deger.substring(t + 1));
        }
        else if (k == 'g') tgAyarla(deger);  // g<bot anahtari>  (bos: kapat)
        else if (k == 'k') blynkAyarla(deger);  // k<Blynk cihaz anahtari>  (bos: kapat)
        else if (k == 'h') tsAyarla(deger);     // h<ThingSpeak yazma anahtari>  (bos: kapat)
        else if (k == 'a') { String j; j.reserve(900); j += F("#A "); taramaJson(j); Serial.println(j); }
      }
      satir = "";
    } else if (satir.length() < 120) {
      satir += ch;
    }
  }
}

// ---------------- Buton ----------------
// Kisa bas: alarm caliyorsa susturur, uyari isigi yaniyorsa kapatir, ikisi de yoksa sesi dener.
// 2 sn basili tut: birakinca kalibre eder.
void butonKontrol(uint32_t simdi) {
  static uint32_t sonOkuma = 0, basZaman = 0;
  static bool basili = false, uzun = false, islem = false;
  if (simdi - sonOkuma < 20) return;  // 20 ms'de bir oku (kontak sicramasini onler)
  sonOkuma = simdi;
  bool b = digitalRead(BUTON_PIN) == LOW;
  if (b && !basili) {
    basili = true; uzun = false; islem = false; basZaman = simdi;
    if (alarm || uyari) { susturVeyaKapat(); islem = true; }
  } else if (b && basili && !uzun && simdi - basZaman >= 2000) {
    uzun = true;
    melodiCal(MEL_BIP);
  } else if (!b && basili) {
    basili = false;
    uint32_t sure = simdi - basZaman;
    if (uzun) kalibreBaslat();
    else if (!islem && sure >= 40 && sure < 1000) testBitis = simdi + 2500;
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(KIRMIZI_LED, OUTPUT);
  pinMode(YESIL_LED, OUTPUT);
  pinMode(BUTON_PIN, INPUT_PULLUP);
  analogWriteRange(255);
  sesKapat();
  Serial.println(F("\n# Deprem dedektoru (WiFi surumu)"));
  ayarYukle();
  bootId = ESP.random();
  olayKaydet(7, millis(), 0, 0, 0, 0, 0, 0);

  // Kablolama testi: LED yanar, buzzer kisa bir acilis melodisi calar (do-mi-sol)
  digitalWrite(KIRMIZI_LED, HIGH);
  const uint16_t notalar[] = {1047, 1319, 1568};
  for (uint16_t n : notalar) { sesCal(n, max(1, 128 * sesSeviye / 100)); delay(120); }
  sesKapat();
  digitalWrite(KIRMIZI_LED, LOW);

  Wire.begin(D2, D1);  // SDA, SCL
  Wire.setClock(400000);
  Wire.beginTransmission(MPU_ADR);
  while (Wire.endTransmission() != 0) {
    Serial.println(F("# HATA: MPU6050 bulunamadi. VCC, GND, SCL->D1, SDA->D2 kablolarini kontrol edin."));
    digitalWrite(KIRMIZI_LED, !digitalRead(KIRMIZI_LED));
    delay(500);
    Wire.beginTransmission(MPU_ADR);
  }
  digitalWrite(KIRMIZI_LED, LOW);
  mpuKur();
  delay(100);
  mpuKimlik = mpuOkuBayt(0x75);
  Serial.printf("# Sensor kimligi (WHO_AM_I): 0x%02X%s\n", mpuKimlik, mpuKimlik == 0x68 ? " = MPU6050" : " (MPU6050 uyumlu)");

  wifiBaslat();
  kalibreBaslat();
}

void loop() {
  static uint32_t sonOrnek = 0, sonKayit = 0, sonHizli = 0, sonYavas = 0;
  uint32_t simdi = millis();

  if (simdi - sonOrnek >= 10) {  // 100 Hz olcum
    sonOrnek = simdi;
    algila(simdi);
    okumaSay++;                  // bulut ozetleri
    tsOrnek++;
    tsToplam += titresim;
    if (titresim > tsTepe) tsTepe = titresim;
    if (titresim > blTepe) blTepe = titresim;
  }

  if (simdi - sonKayit >= 50) {  // 20 Hz grafik verisi
    sonKayit = simdi;
    sira++;
    tampon[sira % TAMPON] = titresim;
    tx[sira % TAMPON] = (int16_t)lroundf(sdx * 1000);
    ty[sira % TAMPON] = (int16_t)lroundf(sdy * 1000);
    tz[sira % TAMPON] = (int16_t)lroundf(sdz * 1000);
    Serial.printf("titresim:%.4f,esik:%.4f,alarm:%.4f,x:%.4f,y:%.4f,z:%.4f\n",
                  titresim, esik, alarm ? esik * 2 : 0.0, sdx, sdy, sdz);
  }

  if (simdi - sonHizli >= 200) {  // USB grafigi icin hizli durum (5 Hz)
    sonHizli = simdi;
    String j;
    j.reserve(220);
    j += F("#Y {");
    hizliJson(j);
    j += '}';
    Serial.println(j);
  }

  if (simdi - sonYavas >= 1000) {  // USB grafigi icin yavas durum (1 Hz); olaylar ayrica "#O" satiriyla gelir
    sonYavas = simdi;
    jsonBas(false);
  }

  butonKontrol(simdi);
  cikislar(simdi);
  seriKomut();
  wifiDongu();
  tgDongu();
  blynkDongu();
  tsDongu();
}
