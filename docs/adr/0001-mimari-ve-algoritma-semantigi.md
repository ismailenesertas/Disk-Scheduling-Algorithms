# ADR-0001: Mimari ve Algoritma Semantiği

- **Durum:** Kabul edildi
- **Tarih:** 2026-12-03

## Bağlam
Proje, İşletim Sistemleri dersindeki altı klasik disk zamanlama algoritmasını simüle eder. Ders kitaplarında SCAN/C-SCAN gibi algoritmaların uç durumları (sınıra gidilip gidilmeyeceği, dairesel dönüşün sayılıp sayılmayacağı) farklı biçimlerde anlatılır. Test beklentilerinin tutarlı olması için bu belirsizlikleri baştan sabitlemek gerekir.

## Karar 1 — Katmanlı mimari
```
Tarayıcı (HTML/CSS/JS + Chart.js) → Express (doğrulama + execFile) → disksim (C11 CLI)
```
- Algoritmaların **tamamı C'dedir**. Node.js ve tarayıcı hiçbir zamanlama hesabı yapmaz.
- C motoru stdout'a tek bir JSON nesnesi yazar. Exit kodları şunlardır: 0 başarı, 1 geçersiz girdi, 2 bellek hatası, 3 dahili hata.
- Node.js motoru `child_process.execFile` ile, argümanları dizi olarak vererek çağırır (shell yok). Zaman aşımı ve çıktı boyutu sınırı uygulanır.
- C motoru kendi doğrulamasını yapar ve asıl otorite odur. Node doğrulaması yalnızca erken ret ve kullanıcı dostu mesaj içindir.

## Karar 2 — Ortak veri modeli
- Tüm algoritmalar `SimStatus run_xxx(const DiskConfig *, SimulationResult *)` imzasını kullanır.
- Algoritmalar yalnızca `head_path` üretir. Toplam ve ortalama hareket tek bir yerde (`metrics.c`) hesaplanır.
- `head_path` kapasitesi `request_count + 3` olarak belirlenir (start + istekler + en fazla iki sınır noktası). Tüm yazmalar `sim_common.c` üzerinden sınır kontrolüyle yapılır.
- Toplam hareket `long long` tipindedir: Windows (LLP64) ortamında `long` 32 bittir.

## Karar 3 — Algoritma uç durumları
| Konu | Karar |
|---|---|
| SSTF eşitliği | Eşit mesafede **küçük silindir numarası** önce seçilir. |
| SCAN sınırı | Seçilen yöndeki istekler bitince kafa, **yalnızca karşı tarafta bekleyen istek varsa** fiziksel sınıra gider. Yoksa son istekte durur (bu durumda sonuç LOOK ile aynıdır). |
| C-SCAN sınırı | Kafa yalnızca dönüşten sonra servis edilecek istek varsa sınıra gider, karşı uca atlar (`jump=true`) ve aynı yönde devam eder. |
| Dairesel dönüş | C-SCAN ve C-LOOK'taki dönüş mesafesi **toplam harekete dahildir** ve hedef noktada `jump=true` ile işaretlenir. |
| C-LOOK geçişi | Gidilen yöndeki son istekten (önde istek yoksa başlangıç konumundan) arkadaki en uç isteğe atlanır. Hedef nokta `PT_REQUEST` + `jump=true` olur. C-LOOK hiçbir zaman `PT_BOUNDARY` üretmez. |
| C-SCAN karşı uçta istek | Atlanan uçta (örn. 0) bir istek varsa ayrı bir sınır noktası eklenmez. Kafa doğrudan o isteğe atlar ve nokta `PT_REQUEST` + `jump=true` olarak işaretlenir. |
| Kafayla aynı silindir | 0 mesafeyle servis edilir. SCAN ailesinde mevcut yön tarafında sayılır. |
| Tekrarlanan istek | Her biri ayrı servis edilir (0 mesafeli adım oluşur). |
| Sınır tekrarı | Kafa zaten sınırdaysa (son istek sınırdaysa) ikinci bir sınır noktası eklenmez. |
| Boş kuyruk | `head_path = [start]`, toplam 0, ortalama 0 (sıfıra bölme yok). |
| Ortalama | `total_head_movement / service_count` |

## Karar 4 — Bellek doğrulama
Geliştirme ortamında (MSYS2 UCRT64 GCC 14.2) AddressSanitizer ve valgrind bulunmadığı için tüm ayırmalar `sim_alloc.c` sarmalayıcılarından geçer. Test çatısı her testten sonra canlı blok sayısının değişmediğini doğrular.

## Sonuçlar
- Testlerin beklenen değerleri bu kurallara göre yazılır. Kural değişirse önce bu ADR güncellenir.
- SCAN sınır kuralı nedeniyle bazı girdilerde SCAN = LOOK ve C-SCAN = C-LOOK olur. Bu durum raporda ayrıca tartışılacaktır.
