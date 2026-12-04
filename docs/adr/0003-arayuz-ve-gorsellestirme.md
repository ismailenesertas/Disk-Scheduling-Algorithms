# ADR-0003: Arayüz ve Görselleştirme Kararları

- **Durum:** Kabul edildi
- **Tarih:** 2026-12-04

## Karar 1 — Arayüz hesaplama yapmaz
Tarayıcı kodu yalnızca girdi toplar (form, rastgele kuyruk üretimi, alıştırma sorusu üretimi) ve C motorundan gelen JSON'u çizer. Kafa yolu, adım mesafeleri, toplam ve ortalama gibi bütün sayılar `disksim` çıktısından okunur. Öğren sayfasındaki "çözümlü örnek" ve "sırayı tahmin et" alıştırmasının doğru cevabı da `/api/simulate` üzerinden motordan alınır.

## Karar 2 — Grafik biçimleri
| Görsel | Biçim | Gerekçe |
|---|---|---|
| Kafa hareketi | Çizgi grafik; x = silindir, y = adım (aşağı doğru zaman) | Ders kitaplarındaki standart disk zamanlama diyagramı |
| Nokta türleri | Şekil ile ayrılır: üçgen = başlangıç, daire = istek, içi boş elmas = sınır | Tek seri olduğu için renk değil şekil kullanılır; renk körlüğünden etkilenmez |
| Dairesel geçiş | Kesikli ve gri segment (`jump = true`) | Servis yapılmayan hareketi ayırt etmek |
| Karşılaştırma | Yatay çubuk grafik, tek renk, değerler çubuk ucunda | Tek ölçü (toplam hareket); algoritmalar kategori ekseninde |
| Kafa yolları | Aynı ölçekte 6 küçük grafik (small multiples) | Algoritmaların davranış farkını yan yana göstermek |

İki farklı ölçüyü (toplam ve ortalama) tek grafikte çift eksenle göstermek yerine ortalama tabloda verilir.

## Karar 3 — Tema
- Koyu ve açık tema bulunur. Seçim `data-theme` özniteliği ile yapılır ve tarayıcıda hatırlanır; ilk açılışta işletim sisteminin tercihi kullanılır.
- Renkler CSS değişkenleridir. Tema değişince grafikler yeni renklerle yeniden çizilir.
- Veri rengi mavidir (doğrulanmış paletin 1. rengi: açık `#257de0`, koyu `#338ced`). Arayüz vurgusu disk aktivite LED'ini çağrıştıran amberdir ve veri renginden ayrı tutulur.

## Karar 4 — Dış kaynaklar
- Chart.js 4.4.7 `public/vendor/` altında yerel kopya olarak bulunur. Uygulama internet bağlantısı olmadan çalışır.
- Fotoğraf: "Hard disk head", Andrew Magill, CC BY 2.0 (Wikimedia Commons). Atıf sayfada ve `public/img/CREDITS.md` dosyasında yer alır. Disk yapısı diyagramı ve logo bu proje için SVG olarak çizilmiştir.
