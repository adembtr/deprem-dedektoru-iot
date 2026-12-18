# Sunum Hazırlığı: IoT Deprem (Sarsıntı) Dedektörü

## 1. Bir dakikada proje (bunu ezberleyin)

> Deprem riski yüksek bir ülkede yaşıyoruz. Gece olan bir sarsıntıyı fark etmek ya da başka şehirdeki
> annemizin evinde ne olduğunu hemen öğrenmek zor. Biz 656 TL'ye bir sarsıntı dedektörü yaptık.
> NodeMCU kartı, MPU6050 ivme sensörüyle saniyede 100 ölçüm alıyor. Sarsıntı olunca siren çalıyor
> ve kırmızı LED yanıp sönüyor. Aynı anda Telegram botu telefona "Deprem algılandı" yazıyor.
> Sarsıntı bitince süre, en yüksek ivme ve şiddeti tablo olarak, titreşimi de grafik olarak gönderiyor.
> Telefondan /sustur ile alarm susturuluyor, /durum ile cihaz soruluyor. İnternet olmasa bile kart
> kendi WiFi ağını açıyor; telefondan canlı grafik izlenebiliyor. Telefon uygulamamız Blynk'te:
> gösterge, geçmiş grafiği, sarsıntı sayacı, eşik ayarı ve sustur düğmesi. Veriler ThingSpeak bulut
> veritabanında dakikada bir saklanıyor; bir ay sonra bile grafik ve tablo (CSV) olarak görülebiliyor.

## 2. Nasıl çalışıyor? (5 adım)

1. **Ölçüm:** MPU6050 saniyede 100 kez 3 eksende ivme ölçer (I²C: SDA = D2, SCL = D1).
2. **Yer çekimini çıkarma:** Açılışta cihaz 2 saniye durgunken yer çekimi ölçülür. Sonra her ölçümden
   çıkarılır; kalan kısım titreşimdir.
3. **Karar:** Titreşim eşiği (0,02 g) aşarsa puan +10, aşmazsa −5. Puan 200'e ulaşınca
   (yaklaşık 0,2 saniye net sarsıntı) alarm başlar. Tek bir darbe (kapı çarpması) puanı 200'e çıkaramaz.
4. **Alarm:** Buzzer (2N2222 transistörle) ve kırmızı LED. Yarım saniye sakin kalınca "sarsıntı durdu" olur;
   ışık bir süre daha yanıp söner (artçı uyarısı).
5. **Bildirim:** Kart internete (ev WiFi'si ya da telefon hotspot'u) bağlıysa Telegram'a yazar:
   başlangıçta uyarı, sonunda rapor tablosu + grafik.
6. **Bulut:** Blynk uygulamasına anlık değer ve deprem bildirimi; ThingSpeak'e dakikada bir 8 alanlı özet
   (en yüksek / ortalama titreşim, sıcaklık, durum, sarsıntı sayısı, PGA, MMI, okuma sayısı).

## 3. Parçalar

| Parça | Görevi | Bağlantı |
|---|---|---|
| NodeMCU v3 (ESP8266) | Beyin + WiFi | USB'den 5 V |
| MPU6050 (GY-521) | İvme + jiroskop sensörü | 3V3, GND, D1, D2 |
| Aktif buzzer + 2N2222 + 1 kΩ | Siren | D5 → 1 kΩ → transistör; buzzer + → VU (5 V) |
| Kırmızı LED + 220 Ω | Alarm ışığı | D6 |
| Yeşil LED + 220 Ω (isteğe bağlı) | "Normal" ışığı | D7 |
| Buton | Kısa bas = sustur, 2 sn bas = kalibre | D3 (dahili pull-up) |

## 4. Demo sırası

1. Cihaz açık, telefon Telegram'da botun sohbetinde.
2. Masayı / kutuyu sallayın → siren + LED, telefona "DEPREM ALGILANDI!".
3. Sallamayı bırakın → birkaç saniye içinde rapor tablosu ve grafik gelir.
4. Telefondan `/durum` ve `/gecmis` yazın (cevap 10 saniyeye kadar sürebilir).
5. Bilgisayarda / telefonda kartın sayfasını açıp canlı grafiği gösterin.
6. Blynk uygulamasında göstergeyi, sayacı ve deprem bildirimini; ThingSpeak kanalında grafikleri gösterin.
7. Raporda devre şeması, maliyet tablosu, iş modeli kanvası ve büyük veri sayfalarını kısaca gösterin.

## 5. Hocanın sorabileceği sorular

**IoT tarafı**
- *Bu projenin IoT kısmı ne?* Cihaz internete bağlanıp Telegram sunucusu üzerinden telefona bildirim
  atıyor ve telefondan komutla kontrol ediliyor (internet üzerinden kontrol).
- *Derste gösterilmeyen hangi platformları kullandınız?* Telegram Bot API, QuickChart (grafik resmi),
  Web Serial (USB kabloyla tarayıcıdan bağlantı), captive portal (WiFi'ye bağlanınca sayfanın kendiliğinden
  açılması) ve mDNS (`deprem.local` adresi).
- *İnternet yoksa ne olur?* Alarm yine çalar. Kart kendi "Deprem" WiFi ağını açar, sayfa 192.168.4.1'de.
  Sadece Telegram mesajı gitmez.
- *Bot anahtarı (token) kodda mı?* Hayır. Sayfadan girilir, kartın belleğinde (EEPROM) saklanır.
- *Başkası bota komut verirse?* Bota ilk `/start` yazan sahip olur; başkalarının komutları yok sayılır.
- *Grafiği kart mı çiziyor?* Hayır. Kart ölçüm sayılarını bir QuickChart adresine yazar, Telegram resmi
  oradan indirir. Böylece kartın küçük belleği yorulmaz.

**Sensör ve algoritma**
- *MPU6050 nasıl çalışır?* MEMS ivmeölçer: çipin içinde mikroskobik bir kütle hareket ettikçe kapasite
  değişir, bu ivmeye çevrilir. 3 eksen ivme + 3 eksen jiroskop; ±8 g aralığında kullandık.
- *g nedir?* 1 g = 9,81 m/s² (yer çekimi ivmesi). Eşiğimiz 0,02 g ≈ 0,2 m/s².
- *Kapı çarpınca alarm verir mi?* Hayır. Alarm için yaklaşık 0,2 saniye sürekli sarsıntı gerekiyor;
  tek darbe puanı yeterince yükseltmez.
- *Şiddeti nasıl hesaplıyorsunuz?* En yüksek ivmeden (PGA) Mercalli şiddeti (MMI) tahmin ediliyor
  (Wald 1999 formülü). Bu **Richter büyüklüğü değil**: büyüklük depremin merkezindeki enerjidir,
  tek bir cihazla ölçülemez. Biz bulunduğumuz yerdeki sarsıntının şiddetini ölçüyoruz.
- *Deprem tahmini yapıyor mu?* Hayır, sarsıntıyı algılıyor. Büyük veri bölümünde çok cihazla
  "saniyeler önceden uyarı" fikri var: merkeze yakın cihazlar sarsıntıyı yakalayınca uzaktakilere
  dalga ulaşmadan haber verilebilir.

**Devre**
- *Buzzer'ı neden transistörle sürdünüz?* ESP8266 pini 3,3 V ve çok az akım verir (~12 mA).
  Buzzer 5 V ile çalışıyor; 2N2222 bir anahtar gibi açıp kapatıyor. 1 kΩ, pinden çekilen akımı sınırlar.
- *LED'e neden 220 Ω?* Akımı sınırlamak için: (3,3 − 2) V / 220 Ω ≈ 6 mA.
- *Butonda neden direnç yok?* Kartın dahili pull-up direnci kullanıldı.
- *Neden NodeMCU, Arduino Uno değil?* WiFi kartın üstünde var, ucuz ve Arduino IDE ile programlanıyor.

**Rapor, iş modeli, büyük veri**
- *Maliyet?* Yaklaşık 656 TL; en pahalıları NodeMCU (227 TL) ve MPU6050 (211 TL).
- *Hedef kitle?* Deprem riski yüksek illerdeki aileler; özellikle evinde yaşlı, engelli ya da küçük çocuk
  olanlar ve onlardan uzakta yaşayan yakınları. Sonra apartman yönetimleri, okullar, iş yerleri.
- *Nasıl para kazanılır?* Cihaz satışı + aylık premium abonelik (aile grubu, SMS) + kurumsal panel +
  anonim veri raporları (sigorta, belediye).
- *Büyük veri nerede?* 100.000 cihaz saniyede 100 bayt gönderse günde ~864 GB eder.
  Altyapı: MQTT (cihazlardan veri toplama) → Kafka (veriyi kaybetmeden sıraya koyma) →
  Flink (saniyeler içinde anlık analiz) + Spark (arşivde toplu analiz) → TimescaleDB (zaman serisi veritabanı).
  Buna Lambda mimarisi deniyor: hızlı katman + toplu katman.
- *Ne tür bilgi çıkar?* Mahalle mahalle sarsıntı haritası, binaların sağlık karnesi, saniyeler önceden
  uyarı, yanlış alarmları ayıklama, zemin etkisi haritası.
- *Hangi UML diyagramları var?* Kullanım durumu, aktivite (algoritma), durum makinesi, sıralama (Telegram akışı).

**Zayıf yönler (sorulursa dürüst olun)**
- Tek cihaz; masanın sallanmasını da sarsıntı sayar (bunu demo için istedik, hassas ayarlandı).
- Telegram'a mesaj giderken kart birkaç saniye meşgul olabilir.
- Güvenlik: Telegram bağlantısında sertifika doğrulaması kapalı (okul projesi). Gerçek üründe açılmalı.

## 5b. Uygulama ve bulut soruları (kısa cevaplar)

Ayrıntılı cevaplar `Hoca_Sorulari_Hazirlik.pdf`'te; raporda Bölüm 4.6–4.8.

- *Telefon uygulaması var mı?* Var: Blynk IoT (şablon "Deprem Dedektoru", 5 sanal pin, 2 olay). Ayrıca Telegram.
- *Veriler tutuluyor mu, bir ay sonra görebilir miyim?* Evet. ThingSpeak'e dakikada bir kayıt: ayda ~43.200,
  yılda ~530.000 (ücretsiz hak yılda 3 milyon). Grafik kendiliğinden çizilir, CSV indirilir.
- *Kaç kere okudu?* Saniyede 100 okuma → günde ~8,6 milyon, ayda ~259 milyon. Her kayıtta field8 = o arada
  yapılan okuma sayısı (~6000/dk).
- *Kaç defa devreye girdi? Elle sayarsam?* Sarsıntı sayacı EEPROM'da (elektrik kesilse de sıfırlanmaz);
  Blynk V2 ve ThingSpeak field5'te. Elle sayım, sayacın doğruluğunu kontrol etmek için kullanılır.
- *Set değerin var mı?* Eşik 0,02 g; web sayfasından ve Blynk kaydırıcısından (V3) değişir, EEPROM'a yazılır.
- *Kaç saniyede bir ölçüyor?* 10 ms'de bir (100 Hz). Bulut: ThingSpeak dakikada 1, Blynk 5 dk'da 1
  (deprem ve canlı izlemede saniyede 1).
- *Ne ile sıkıştırıyor, nasıl gönderiyor?* Zip yok; kart veriyi kendisi özetliyor (6000 okuma → 1 kayıt,
  ~700 kat az). Telegram HTTPS, Blynk TCP, ThingSpeak HTTP GET.
- *Akım nerede?* Akım ölçmüyoruz, ivme ölçüyoruz. Tüketim tahmini ~90 mA × 5 V ≈ 0,45 W (rapor Tablo 4).
- *Sensör dijital mi analog mu?* Dijital: MEMS, içinde 16 bit ADC, I²C ile okunur; A0 kullanılmıyor.
- *Elektrik kesilirse?* Ayarlar ve sayaç EEPROM'da kalır; elektrik gelince kendiliğinden bağlanır.
  Üründe pil yedeği önerdik.
- *Bu veritabanı büyük veri mi?* Tek cihaz değil (yılda ~530 bin satır, tek bilgisayara sığar).
  100.000 cihazda büyük veri: MQTT + Kafka + Flink + TimescaleDB + Spark (rapor Bölüm 8).
- *Kaça satarsın?* Prototip 656 TL; seri üretimde birim ~300–350 TL, satış ~900 TL, premium ~39 TL/ay
  (tahmin, rapor Bölüm 7.2).

## 6. Kim neyi anlatsın (öneri)

- **Ayman:** Donanım (parçalar, devre şeması, transistör, LED) ve maliyet tablosu.
- **Adem:** Algoritma, Telegram / IoT kısmı, iş modeli ve büyük veri.
- Demoyu birlikte yapın: biri sallasın, diğeri telefondaki mesajları göstersin.
