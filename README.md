# Parlayan Kümeler

**ESP32** tabanlı, **matematiksel küme işlemlerini fiziksel LED'lerle** gösteren
eğitim cihazı. Üç kümeli (A, B, C) bir **Venn diyagramının 7 ayrık bölgesi**
birer LED'e karşılık gelir. Cihaz kendi Wi-Fi ağını açar; telefondan girilen
web panelinde bir küme ifadesi kurulur veya quiz çözülür, cihaz da o kümeye
denk gelen bölgeleri **fiziksel olarak yakar**.

> **TÜBİTAK 4006** Bilim Fuarı için okulda geliştirilmiştir.

---

## Venn bölgeleri → LED eşlemesi

7 ayrık bölge, 7 dijital LED (adreslenebilir değil — her bölge bir GPIO):

| # | Bölge | (A,B,C) | GPIO |
|---|-------|---------|------|
| 0 | yalnız A | (1,0,0) | `25` |
| 1 | yalnız B | (0,1,0) | `26` |
| 2 | yalnız C | (0,0,1) | `27` |
| 3 | yalnız A∩B | (1,1,0) | `32` |
| 4 | yalnız A∩C | (1,0,1) | `33` |
| 5 | yalnız B∩C | (0,1,1) | `13` |
| 6 | A∩B∩C | (1,1,1) | `14` |

Cihaz bir formülü **her bölge için ayrı ayrı** değerlendirir; ifade o bölge
için doğruysa o LED yanar. Sonuç 7 bitlik bir maskedir.

## İki mod

**🎛️ Serbest Mod** — Ekran klavyesiyle bir küme ifadesi kurarsın
(ör. `A ∪ B`, `(A ∪ B)′`, `A ∩ B′`). Cihaz doğru LED'leri yakar; aynı desen
web'deki SVG Venn diyagramında da vurgulanır. Desteklenen işlemler:

| İşlem | Sembol | Anlamı |
|-------|--------|--------|
| Birleşim | `∪` | veya |
| Kesişim | `∩` | ve |
| Fark | `−` | `A − B = A ∩ B′` |
| Tümleyen | `′` | değil |
| Parantez | `( )` | önceliklendirme |

**❓ Quiz Modu** — Cihaz rastgele bir formül seçip LED desenini yakar ve
*"Bu desen hangi formüle eşittir?"* diye 4 şıklı sorar. 26 formülük bir bankadan,
**3 zorluk seviyesinde** (kolay / orta / zor) soru üretir; çeldiriciler farklı
desenlerden seçilir. Doğru/yanlışa göre LED'lerde ödül veya hata animasyonu
oynar ve skor tutulur.

## Nasıl çalışır?

- **`formula_parser`** — Token dizisini (`A`,`B`,`C`,`∪`,`∩`,`−`,`′`,`( )`)
  işleyen özyinelemeli inişli (recursive-descent) bir ayrıştırıcı; her bölge
  için ifadeyi değerlendirip 7 bitlik maske üretir. Hatalı ifadede Türkçe hata
  mesajı döner ("Kapanış parantezi eksik" vb.).
- **`led_controller`** — Maskeyi 7 pine yazar; `millis()` tabanlı bloklamayan
  animasyon durum makinesi (açılış taraması, ödül chase'i, hata flaşı).
- **`quiz_engine`** — Zorluk etiketli formül bankası, rastgele soru + benzersiz
  çeldirici üretimi, şık karıştırma, skor/doğruluk denetimi.

## Wi-Fi paneli

- **Ağ adı:** `ParlayanKumeler` (şifresiz)
- **Adres:** <http://192.168.4.1> veya <http://parlayan.local>
- **Captive portal:** Ağa bağlanınca panel çoğu cihazda otomatik açılır.

| Uç nokta | Yöntem | İşlev |
|----------|--------|-------|
| `/` | GET | Panel (HTML + SVG Venn) |
| `/api/formula` | POST | `{tokens:[...]}` → formülü değerlendir, LED'leri yak, maske döner |
| `/api/clear` | POST | Tüm LED'leri söndür |
| `/api/quiz/new` | POST | `{difficulty}` → yeni soru (desen + 4 şık) |
| `/api/quiz/answer` | POST | `{id, choice}` → doğru mu, skor, toplam |

## Donanım

| Bileşen | Görev | Pin |
|---------|-------|-----|
| **ESP32** geliştirme kartı | İşlemci + Wi-Fi | — |
| **7 × LED** (basit, adreslenebilir değil) | Venn bölgeleri | `25, 26, 27, 32, 33, 13, 14` |

Fiziksel buton yoktur; tüm etkileşim web panelindendir. Her LED'e uygun seri
direnç (220–330 Ω) kullan.

## Kurulum ve yükleme

Arduino IDE:

1. **ESP32** kart desteğini kur.
2. Kütüphane: **ArduinoJson**. Diğerleri ESP32 çekirdeğiyle gelir.
3. `parlayan_kumeler.ino`'yu aç ve yükle.
4. `ParlayanKumeler` ağına bağlan, paneli aç.

## Dosya yapısı

```
parlayan_kumeler/
├── parlayan_kumeler.ino   # SoftAP + captive portal + mDNS, HTTP route'ları, ana döngü
├── formula_parser.h       # küme ifadesi ayrıştırıcı → 7 bölge bitmask
├── led_controller.h       # 7 GPIO LED sürücüsü + animasyon durum makinesi
├── quiz_engine.h          # 26 formülük banka, soru/çeldirici üretimi, skor
└── web_assets.h           # gömülü web paneli (HTML/CSS/JS + SVG Venn, PROGMEM)
```

## Notlar

- LED'ler adreslenebilir (WS2812/NeoPixel) **değildir**; her bölge tek bir
  dijital pinle sürülür.
- Erişim noktası şifresizdir (sınıf/fuar ortamı içindir).
- `build/` klasörü derleyici çıktısıdır; repoya dahil edilmez (`.gitignore`).
