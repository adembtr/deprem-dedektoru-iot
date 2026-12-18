# IoT Tabanlı Deprem (Sarsıntı) Dedektörü

Sakarya Üniversitesi · Nesnelerin İnterneti ve Uygulamaları dönem projesi

NodeMCU (ESP8266) + MPU6050 ile sarsıntıyı algılayan; buzzer ve LED ile alarm veren, canlı web arayüzü sunan
ve Telegram botu üzerinden bildirim gönderip komut alan IoT cihazı. Telefon uygulaması Blynk IoT,
bulut veritabanı ThingSpeak (dakikada bir özet kayıt; geçmiş grafik ve CSV).

## İçerik

| Dosya / klasör | Ne var |
|---|---|
| `Deprem_Dedektoru_Proje_Raporu.pdf` | Proje raporu (PDF) |
| `Deprem_Dedektoru_Proje_Raporu.docx` | Raporun düzenlenebilir hâli (Word) |
| `kod/deprem_wifi/` | Kartın kodu (Arduino IDE ile açılır; `sayfa.h` = web arayüzü) |
| `kod/Deprem.html` | Kartı USB kabloyla bağlayınca Chrome/Edge'de açılan sayfa |
| `diyagramlar/` | Rapordaki şekiller (UML, devre şeması, breadboard, iş modeli kanvası, büyük veri mimarisi) |
| `diyagramlar/kaynak/` | Şekillerin kaynak dosyaları (PlantUML, SVG) ve raporu üreten script |
| `EKSIKLER.txt` | Teslimden önce tamamlanacaklar |
| `SUNUM_HAZIRLIK.md` | Sunum notu: 1 dakikalık anlatım, demo sırası, olası sorular ve cevaplar |
| `Hoca_Sorulari_Hazirlik.pdf` | Hocanın sorabileceği sorular ve bizim projeye göre cevaplar (kaynağı `hazirlik/`) |

## Kurulum (kısa)

1. Arduino IDE'ye ESP8266 kart paketini kur, kart olarak **NodeMCU 1.0 (ESP-12E)** seç.
2. `kod/deprem_wifi/deprem_wifi.ino` dosyasını aç ve karta yükle.
3. Kartın açtığı **Deprem** WiFi ağına bağlan; sayfa kendiliğinden açılır (ya da `http://192.168.4.1`).
4. WiFi şifresi, Telegram bot anahtarı, Blynk cihaz anahtarı ve ThingSpeak yazma anahtarı koda yazılmaz;
   sayfadan girilir ve kartın belleğinde saklanır.
