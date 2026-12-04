# Disk Scheduling Simulator — Proje Raporu

**Ders:** İşletim Sistemleri
**Bölüm:** Karadeniz Teknik Üniversitesi, Yazılım Mühendisliği 3. sınıf
**Proje:** Bireysel proje
**Teslim:** 2 Ocak 2027

---

## 1. Giriş

Derste disk zamanlama algoritmalarını işlerken hep aynı örnek üzerinden (disk 0–199, kafa 53) elle çözüm yaptık. Elle çözerken en çok zorlandığım şey, SCAN ile LOOK ya da C-SCAN ile C-LOOK arasındaki küçük farkların toplam harekete nasıl yansıdığını görmekti. Bu projede bu algoritmaları bir programa yaptırıp sonuçlarını yan yana görmek istedim.

Projede altı algoritmayı C11 ile yazdım: FCFS, SSTF, SCAN, C-SCAN, LOOK ve C-LOOK. Ardından bunları kullanan bir Node.js sunucusu ve tarayıcıda çalışan bir arayüz hazırladım. Arayüzde kafanın hareketi grafik üzerinde adım adım görülebiliyor ve altı algoritma aynı girdiyle karşılaştırılabiliyor. Sonradan bir de "Öğren" bölümü ekledim. Bu bölümde her algoritmanın kuralları, çözülmüş bir örnek ve servis sırasını tahmin etmeye çalıştığım küçük bir alıştırma var. "Sektörde" sekmesi için Linux çekirdek belgelerini, Red Hat belgelerini ve Linux kaynak kodunu inceledim. Bu sekmede bugün gerçekten kullanılan zamanlayıcıları (none, mq-deadline, bfq, kyber ve diskin kendi içindeki NCQ sıralaması) ders kitabındaki algoritmalarla karşılaştırdım.

Projede kendime koyduğum en önemli kural şuydu: **bütün hesaplamalar C tarafında yapılacak.** Sunucu ve arayüz yalnızca veriyi taşıyıp gösteriyor.

## 2. Problem Tanımı

Program kullanıcıdan şunları alıyor:

| Girdi | Anlamı | Sınır |
|---|---|---|
| `min`, `max` | Diskin silindir aralığı | `0 ≤ min < max ≤ 1 000 000` |
| `head` | Kafanın başladığı silindir | `min` ile `max` arasında |
| `requests` | İstek kuyruğu (geliş sırasıyla) | En fazla 1000 istek, boş olabilir, aynı silindir tekrar edebilir |
| `direction` | Başlangıç yönü | `LEFT` (küçülen) veya `RIGHT` (büyüyen) |

Her algoritma için şunları hesaplıyorum:

- **Servis sırası** (`service_order`)
- **Kafa yolu** (`head_path`): kafanın uğradığı her nokta. Her noktanın türü var: başlangıç (`START`), istek (`REQUEST`) veya disk sınırı (`BOUNDARY`). Kafa o noktaya C-SCAN/C-LOOK dönüşüyle geldiyse `jump = true` oluyor.
- **Adımlar** (`steps`): her adımda kafanın kaç silindir gittiği
- **Toplam kafa hareketi** = ardışık noktalar arasındaki farkların mutlak değerlerinin toplamı (dönüş hareketi dahil)
- **Ortalama kafa hareketi** = toplam / servis edilen istek sayısı. Kuyruk boşsa sıfıra bölmemek için 0 kabul ediyorum.

Projede yalnızca seek mesafesini hesaplıyorum. Dönme gecikmesini ve aktarım süresini hesaba katmadım. Kuyruk da en başta belli; isteklerin zaman içinde gelmesini simüle etmedim. Bunun sonuçlara etkisini son bölümde anlattım.

## 3. Disk Zamanlama Kavramı

Sabit disk, aynı mil üzerinde dönen plakalardan oluşuyor. Plakaların yüzeyi iç içe halkalara, yani **izlere** (track) ayrılmış. Bütün plakalarda aynı yarıçaptaki izlerin oluşturduğu yapıya **silindir** deniyor. Okuma/yazma kafaları tek bir kola bağlı olduğu için hep birlikte hareket ediyor. Kafa bir silindire geldiğinde o silindirdeki bütün izlere erişebiliyor.

Bir okuma/yazma isteğinin süresi üç parçadan oluşuyor:

```
toplam süre = seek time        + rotational latency      + transfer time
              (kolun hareketi)    (sektörün altına gelmesi)  (verinin okunması)
```

Seek time genelde en uzun parça ve kafanın kaç silindir gittiğiyle kabaca orantılı. Bu yüzden işletim sistemi bekleyen istekleri uygun bir sırayla işleyerek kafanın toplam hareketini azaltmaya çalışıyor. Ama sadece hareketi azaltmak yetmiyor. Hiçbir isteğin sonsuza kadar bekletilmemesi (**starvation** olmaması) ve bekleme sürelerinin makul olması da gerekiyor. Algoritmalar bu iki hedef arasında farklı dengeler kuruyor.

## 4. Algoritmaların Çalışma Mantığı

Örneklerin hepsinde kitaptaki senaryoyu kullandım: disk 0–199, kafa 53, kuyruk `98, 183, 37, 122, 14, 124, 65, 67`. Yollarda `B` disk sınırı, `⇢` dairesel geçiş anlamına geliyor. **Tablolardaki yolları ve toplamları elle değil, kendi programımın (`disksim`) çıktısından aldım.** Elle yaptığım hesaplarla da karşılaştırdım ve hepsi tuttu.

### 4.1 Uç durumlar için verdiğim kararlar

Kodu yazmaya başlamadan önce bazı durumların farklı kaynaklarda farklı anlatıldığını fark ettim. Örneğin bazı kaynaklarda SCAN her zaman sınıra kadar gidiyor, bazılarında gitmiyor. Testlerimin tutarlı olması için bu kuralları baştan belirleyip `docs/adr/0001` dosyasına yazdım:

| Durum | Verdiğim karar |
|---|---|
| SSTF'de iki istek eşit uzaklıktaysa | Silindir numarası küçük olan seçilir |
| SCAN / C-SCAN sınıra gider mi? | **Sadece gerekirse**: dönüşten sonra servis edilecek istek varsa sınıra gider, yoksa son istekte durur |
| C-SCAN / C-LOOK dönüş hareketi | Toplama **dahil**. Kafa fiziksel olarak hareket ettiği için böyle karar verdim. Dönülen nokta `jump = true` olarak işaretlenir |
| İstek kafayla aynı silindirdeyse | 0 mesafeyle hemen servis edilir |
| Son istek tam sınırdaysa | Aynı noktaya bir de "sınır" noktası eklenmez |
| C-SCAN'de atlanan uçta istek varsa | Kafa ayrıca sınıra uğramadan doğrudan o isteğe atlar |

### 4.2 FCFS (First Come, First Served)

En basit algoritma bu: istekler geldiği sırayla işleniyor, kafanın nerede olduğuna hiç bakılmıyor.

| Yol | Toplam | Ortalama |
|---|---|---|
| 53 → 98 → 183 → 37 → 122 → 14 → 124 → 65 → 67 | 640 | 80 |

Kimse beklemede unutulmuyor, yani starvation yok. Ama kafa sürekli bir uçtan diğerine gidiyor. Örneğin 183 → 37 adımı tek başına 146 silindir.

### 4.3 SSTF (Shortest Seek Time First)

Her adımda kafaya en yakın istek seçiliyor.

| Yol | Toplam | Ortalama |
|---|---|---|
| 53 → 65 → 67 → 37 → 14 → 98 → 122 → 124 → 183 | 236 | 29.5 |

Hareket FCFS'ye göre çok azalıyor. Yine de SSTF her zaman en iyi sonucu vermiyor. Bunu küçük bir örnekle denedim: kafa 50'de, kuyruk {45, 56, 0}. SSTF önce 45'e, sonra 56'ya, en son 0'a gidiyor ve toplam 72 silindir ediyor. 56 → 45 → 0 sırası ise 62 silindirde bitiyor.

SSTF'nin bir de starvation sorunu var. Bunu bir testle gösterdim: kafa 100'de, kuyruk {0, 98, 102, 96, 104}. Kuyruğa ilk gelen istek 0 olduğu halde en son servis ediliyor, çünkü kafanın etrafında hep daha yakın istekler var.

### 4.4 SCAN (Asansör algoritması)

Kafa bir yöne gidiyor ve yolundaki istekleri sırayla alıyor. Arkada bekleyen istek varsa sınıra kadar gidip geri dönüyor.

| Yön | Yol | Toplam | Ortalama |
|---|---|---|---|
| RIGHT | 53 → 65 → 67 → 98 → 122 → 124 → 183 → 199ᴮ → 37 → 14 | 331 | 41.375 |
| LEFT | 53 → 37 → 14 → 0ᴮ → 65 → 67 → 98 → 122 → 124 → 183 | 236 | 29.5 |

Aynı kuyrukta yalnızca yönü değiştirmek 95 silindirlik fark yaratıyor. Bunun sebebini şöyle açıklayabilirim:
- RIGHT yönünde kafa önce 199'a gidiyor (146), sonra 14'e dönüyor (185).
- LEFT yönünde önce 0'a gidiyor (53), sonra 183'e dönüyor (183).

### 4.5 C-SCAN (Circular SCAN)

İstekler yalnızca tek yönde işleniyor. Kafa sınıra ulaşınca diğer uca atlıyor ve aynı yönde devam ediyor.

| Yön | Yol | Toplam | Ortalama |
|---|---|---|---|
| RIGHT | … → 183 → 199ᴮ ⇢ 0ᴮ → 14 → 37 | 382 | 47.75 |
| LEFT | 53 → 37 → 14 → 0ᴮ ⇢ 199ᴮ → 183 → 124 → 122 → 98 → 67 → 65 | 386 | 48.25 |

SCAN'den daha fazla hareket yapıyor. Avantajı şurada: SCAN dönerken az önce taradığı bölgeye geri geliyor ve diğer uçta bekleyen istekler daha uzun bekliyor. C-SCAN her zaman aynı yönde taradığı için bekleme süreleri daha eşit oluyor.

### 4.6 LOOK

SCAN ile aynı mantıkta çalışıyor ama sınıra gitmiyor, o yöndeki son istekte dönüyor.

| Yön | Yol | Toplam | Ortalama |
|---|---|---|---|
| RIGHT | 53 → 65 → … → 183 → 37 → 14 | 299 | 37.375 |
| LEFT | 53 → 37 → 14 → 65 → … → 183 | 208 | 26 |

RIGHT yönünde SCAN 331, LOOK 299 yapıyor. Aradaki 32 silindir, SCAN'in 183'ten 199'a gidip geri gelmesinden (16 + 16) kaynaklanıyor.

### 4.7 C-LOOK

C-SCAN gibi tek yönlü ama sınıra gitmiyor. Son istekten diğer taraftaki en uç isteğe doğrudan atlıyor.

| Yön | Yol | Toplam | Ortalama |
|---|---|---|---|
| RIGHT | 53 → … → 183 ⇢ 14 → 37 | 322 | 40.25 |
| LEFT | 53 → 37 → 14 ⇢ 183 → 124 → 122 → 98 → 67 → 65 | 326 | 40.75 |

C-SCAN ile arasındaki 60 silindirlik farkı şöyle hesapladım. C-SCAN'de 183'ten sonraki hareket 16 + 199 + 14 = 229 silindir. C-LOOK'ta aynı iş tek bir atlamayla, 169 silindirde bitiyor.

## 5. Sistem Mimarisi

Projeyi üç parçaya ayırdım:

```
┌──────────────────────┐  HTTP/JSON  ┌───────────────────────┐   argümanlar   ┌───────────────────────┐
│ Tarayıcı             │ ──────────▶ │ Express sunucusu      │ ─────────────▶ │ disksim (C11)         │
│ HTML, CSS, JS        │             │ - girdiyi kontrol et  │   execFile     │ - girdiyi oku/kontrol │
│ Chart.js             │ ◀────────── │ - motoru çalıştır     │ ◀───────────── │ - 6 algoritma         │
│ - girdi topla        │             │ - hata kodunu çevir   │  stdout JSON   │ - sonucu JSON yaz     │
│ - sonucu çiz         │             │                       │  + exit kodu   │                       │
└──────────────────────┘             └───────────────────────┘                └───────────────────────┘
```

- **C motoru (`disksim`)** tek başına çalışabilen bir komut satırı programı. Sonucu stdout'a JSON olarak yazıyor. Durumu exit koduyla bildiriyor: 0 başarılı, 1 geçersiz girdi, 2 bellek hatası, 3 dahili hata.
- **Sunucu** motoru `execFile` ile çalıştırıyor. Kullanıcının yazdıklarını bir komut metnine eklemek yerine argüman dizisi olarak verdiğim için arada shell çalışmıyor. Böylece biri istek listesine `1 & del *.*` gibi bir şey yazsa bile bu bir komut olarak çalıştırılamıyor. Motora 5 saniyelik zaman sınırı koydum. Çıktı boyutunu da 4 MiB ile sınırladım; en büyük girdide (1000 istek, ALL) çıktıyı ölçtüğümde yaklaşık 780 KB çıkmıştı. Motorun exit kodunu HTTP koduna çeviriyorum: 1 → 400, 2/3 → 500, zaman aşımı → 504, anlamsız çıktı → 502.
- **Arayüz** yalnızca formdan girdiyi alıyor ve sunucudan gelen sonucu çiziyor. Öğren bölümündeki çözümlü örneklerin ve tahmin alıştırmasının doğru cevabını da JavaScript'te hesaplamıyorum; onları da motora soruyorum. Böylece aynı algoritmanın iki farklı yerde yazılıp birbirinden farklı sonuç vermesi riskini ortadan kaldırdım.

Girdiyi iki yerde kontrol ediyorum. Sunucu hatalı bir isteği motoru hiç çalıştırmadan geri çeviriyor. Motor ise kendi başına çalıştırıldığında da güvenli olsun diye kendi kontrolünü yapıyor.

## 6. Kullanılan Teknolojiler

| Ne için | Teknoloji | Kullandığım sürüm |
|---|---|---|
| İşletim sistemi | Windows 11 | — |
| C derleyici | GCC (MSYS2 UCRT64) | 14.2.0 |
| Derleme | GNU Make (`mingw32-make`) | 4.4.1 |
| Sunucu | Node.js + Express | 26.13.1 + 5.3.0 |
| Grafikler | Chart.js | 4.4.7 |
| Testler | Kendi yazdığım C test çatısı, `node:test`, headless Chrome | — |

C kodunu `-std=c11 -Wall -Wextra -Wpedantic -Werror` bayraklarıyla derliyorum, yani en küçük uyarı bile derlemeyi durduruyor. Proje bu ayarlarla uyarısız derleniyor. Express dışında hiçbir npm paketi kullanmadım. Chart.js'i de internete bağlı kalmasın diye projenin içine kopyaladım.

## 7. C İmplementasyon Detayları

### 7.1 Dosyalar

| Dosya | Ne yapıyor |
|---|---|
| `disk_types.h` | Ortak yapılar: `DiskConfig` (girdi), `SimulationResult` (çıktı), `PathPoint`, enum'lar |
| `fcfs.c`, `sstf.c`, `scan.c`, `cscan.c`, `look.c`, `clook.c` | Her algoritma ayrı dosyada |
| `sim_common.c` | Sonuç yapısını açma/kapama, yola nokta ekleme, isteklerin sıralı kopyası |
| `validation.c` | Girdi kontrolü ve hata mesajları |
| `metrics.c` | Toplam ve ortalama hareketin hesabı |
| `parse.c` | Komut satırındaki metinleri sayıya çevirme |
| `algorithms.c` | Algoritma isimleri ve fonksiyon tablosu |
| `cli.c`, `json_output.c`, `main.c` | Argümanları okuma, JSON yazma, programın girişi |
| `sim_alloc.c` | Bellek sızıntısını saymak için `malloc`/`free` sarmalayıcıları |

### 7.2 Ortak yapı

Altı algoritmanın hepsi aynı şekilde çağrılıyor:

```c
typedef struct {
    int min_cylinder;
    int max_cylinder;
    int initial_head;
    Direction direction;
    const int *requests;   // const: algoritmalar kullanıcının kuyruğunu değiştirmesin
    size_t request_count;
} DiskConfig;

SimStatus run_scan(const DiskConfig *cfg, SimulationResult *out);
```

`SimStatus` değerlerini (0–3) bilerek exit kodlarıyla aynı seçtim, böylece `main` bu değeri doğrudan döndürebiliyor. `ALL` modunda algoritmaları sırayla çağırmak için `switch` yerine bir fonksiyon işaretçisi dizisi kullandım.

### 7.3 Dikkat ettiğim noktalar

- **Algoritmalar mesafe hesaplamıyor.** Her algoritma sadece kafanın nereye gittiğini (`head_path`) kaydediyor. Toplam ve ortalamayı tek bir fonksiyon (`metrics_finalize`) hesaplıyor. Böylece altı algoritma da aynı formülle ölçülüyor.
- **Girdi dizisi `const`.** SCAN ailesi istekleri sıralamak zorunda, ama bunu kendi kopyası üzerinde `qsort` ile yapıyor. Kullanıcının dizisini yerinde sıralasaydı, `ALL` modunda ondan sonra çalışan FCFS sıralı listeyi görür ve yanlış sonuç verirdi. Her algoritma için bunu kontrol eden ayrı bir test yazdım.
- **Dizi sınırları.** `head_path` için en baştan `n + 3` yer ayırıyorum (başlangıç + istekler + en fazla iki sınır noktası). Diziye doğrudan yazmıyorum; yazma işlemi tek bir fonksiyondan geçiyor ve yer kalmadıysa hata döndürüyor.
- **`size_t` ile geriye sayma.** SCAN'de istekleri büyükten küçüğe dolaşırken `for (i = k; i > 0; i--)` yazıp `sorted[i - 1]` kullandım. `size_t` işaretsiz olduğu için `i >= 0` koşulu hiçbir zaman yanlış olmaz ve döngü sonsuza gider.
- **Taşma.** Windows'ta `long` 32 bit olduğu için toplam hareketi `long long` olarak tuttum; en kötü durumda toplam yaklaşık 10⁹'a çıkabiliyor. Sayıları okurken `atoi` yerine `strtoll` kullandım. `atoi`, `"12a"` gibi hatalı girdileri ve taşan sayıları sessizce kabul ediyor; `strtoll` ile bunları yakalayabiliyorum.
- **Bellek.** Her `malloc`/`calloc` dönüşünü kontrol ediyorum ve hata olursa o ana kadar ayrılanları bırakıyorum. Bilgisayarımdaki MinGW ortamında valgrind ve AddressSanitizer olmadığı için kendi sayaçlı sarmalayıcılarımı yazdım. Her test bittiğinde açık blok kalıp kalmadığı kontrol ediliyor.

## 8. Örnek Çalıştırmalar

Programı komut satırından şöyle çalıştırıyorum:

```text
> disksim --algo C-LOOK --min 0 --max 199 --head 53 --dir RIGHT --requests 98,183,37,122,14,124,65,67
{
  "status": "ok",
  "input": {"min_cylinder": 0, "max_cylinder": 199, "initial_head": 53, "direction": "RIGHT", "requests": [98, 183, 37, 122, 14, 124, 65, 67]},
  "results": [
    {
      "algorithm": "C-LOOK",
      "service_order": [65, 67, 98, 122, 124, 183, 14, 37],
      "service_count": 8,
      "head_path": [..., {"cylinder": 183, "type": "REQUEST", "jump": false}, {"cylinder": 14, "type": "REQUEST", "jump": true}, ...],
      "path_count": 9,
      "total_head_movement": 322,
      "average_head_movement": 40.25,
      "steps": [..., {"from": 183, "to": 14, "distance": 169, "jump": true}, ...]
    }
  ]
}
```

Kafa konumu diskin dışında olursa program 1 koduyla çıkıyor ve hatayı açıklıyor:

```text
> disksim --algo SCAN --min 0 --max 199 --head 300 --requests 1
{ "status": "error", "code": "INVALID_INPUT", "message": "başlangıç kafa konumu disk aralığının dışında" }
```

Web arayüzünden iki ekran:

| Simülasyon (C-SCAN) | Karşılaştırma |
|---|---|
| ![](img/sim-light.png) | ![](img/cmp-light.png) |

Simülasyon ekranında grafiğin altındaki kaydırıcıyla kafanın hareketini adım adım izleyebiliyorum. C-SCAN'deki 199 → 0 dönüşü kesikli çizgiyle gösteriliyor.

## 9. Performans Karşılaştırması

Bu bölümdeki bütün sayıları `disksim --algo ALL` çıktısından topladım. Rastgele denemelerde sabit tohumlu bir sayı üreteci kullandım, yani deneyler aynı sonuçlarla tekrar edilebiliyor.

### 9.1 Kitap örneği

| Algoritma | RIGHT toplam | RIGHT ortalama | LEFT toplam | LEFT ortalama |
|---|---|---|---|---|
| FCFS | 640 | 80 | 640 | 80 |
| SSTF | **236** | **29.5** | 236 | 29.5 |
| SCAN | 331 | 41.375 | 236 | 29.5 |
| C-SCAN | 382 | 47.75 | 386 | 48.25 |
| LOOK | 299 | 37.375 | **208** | **26** |
| C-LOOK | 322 | 40.25 | 326 | 40.75 |

### 9.2 Rastgele denemeler

50 deneme yaptım; her denemede 100 istek var, disk 0–4999, kafa ve yön rastgele. İki farklı dağılım denedim: isteklerin diske eşit yayıldığı durum ve isteklerin %80'inin kafanın ±300 silindir yakınında toplandığı durum.

| Algoritma | Eşit dağılım: ort. toplam | istek başına | kaç denemede en iyi* | Kümelenmiş: ort. toplam | istek başına | kaç denemede en iyi* |
|---|---|---|---|---|---|---|
| FCFS | 170 016 | 1700.2 | 0 | 76 034 | 760.3 | 0 |
| SSTF | **7 484** | **74.8** | 32 | **6 647** | **66.5** | 22 |
| SCAN | 7 699 | 77.0 | 0 | 7 437 | 74.4 | 3 |
| C-SCAN | 9 934 | 99.3 | 0 | 9 990 | 99.9 | 0 |
| LOOK | 7 604 | 76.0 | 32 | 7 071 | 70.7 | 35 |
| C-LOOK | 9 747 | 97.5 | 0 | 9 207 | 92.1 | 0 |

\* Eşitlik olduğunda iki algoritmayı da saydım.

### 9.3 Büyük kuyruk (1000 istek, disk 0–99 999, kafa 50 000, RIGHT)

| FCFS | SSTF | SCAN | C-SCAN | LOOK | C-LOOK |
|---|---|---|---|---|---|
| 33 458 606 | 149 920 | 149 998 | 199 994 | **149 912** | 199 908 |

### 9.4 Sonuçlardan çıkardıklarım

- FCFS diğerlerinden çok daha kötü: en iyi algoritmaya göre kümelenmiş denemelerde yaklaşık 11 kat, 1000 istekte ise yaklaşık 220 kat daha fazla hareket yapıyor. Kuyruk büyüdükçe fark da büyüyor.
- SSTF ortalamada en az hareketi yapıyor ama her denemede en iyi değil. Kümelenmiş istek dağılımında LOOK, SSTF'den daha çok denemede (35'e karşı 22) en iyi sonucu verdi. Bu, 4.3'te küçük bir örnekle gösterdiğim "SSTF optimal değil" sonucunu deneyle de doğruladı.
- LOOK hiçbir denemede SCAN'den, C-LOOK da C-SCAN'den kötü çıkmadı. Bunu rastgele girdilerle otomatik olarak da test ettim (Bölüm 11).
- C-SCAN ve C-LOOK yaklaşık %25–30 daha fazla hareket yapıyor. Bunun karşılığında bütün silindirlere aynı yönde, daha eşit bir servis sağlıyorlar.
- Kuyruk büyüdükçe SSTF, SCAN ve LOOK neredeyse aynı sonuca yaklaşıyor; 1000 istekte aralarındaki fark binde birin altında. İstekler bu kadar sık olunca kafa zaten her yerin yanından geçiyor.

Hızı da ölçtüm. 1000 istekle altı algoritmanın hepsinin çalışması 20 denemenin ortancasında **15 ms** sürdü; kitap örneğinde bu süre 6.3 ms. Bu ölçüm programın başlatılmasını da kapsıyor ve sürenin büyük kısmı zaten oradan geliyor.

## 10. Zaman ve Alan Karmaşıklığı

n, istek sayısını gösteriyor.

| Algoritma | Zaman | Alan | Neden |
|---|---|---|---|
| FCFS | O(n) | O(n) | Kuyruğu bir kez dolaşıyor |
| SSTF | O(n²) | O(n) | Her adımda kalan bütün istekleri tarıyor. Servis edilen isteği, son elemanı onun yerine koyarak O(1)'de siliyorum |
| SCAN | O(n log n) | O(n) | Sıralama (`qsort`) baskın, sonrası O(n) |
| C-SCAN | O(n log n) | O(n) | Aynı |
| LOOK | O(n log n) | O(n) | Aynı |
| C-LOOK | O(n log n) | O(n) | Aynı |

Alanın çoğu sonuç dizilerinden geliyor: `service_order` n eleman, `head_path` n + 3 eleman. SSTF ve SCAN ailesi bunlara ek olarak n elemanlık bir çalışma kopyası tutuyor.

SSTF'yi daha hızlı yazmak mümkündü: istekler sıralanıp kafanın iki yanına birer işaretçi konursa O(n log n)'e iniyor. Ama en fazla 1000 istek olduğu ve mevcut çözüm 15 ms'nin altında kaldığı için okunması kolay olan O(n²) çözümü tercih ettim.

## 11. Test Sonuçları

Bütün testleri tek komutla (`node scripts/test-all.mjs`) çalıştırdım ve **hepsi geçti**. Aşağıdaki sayılar o çalıştırmanın çıktısından:

| Ne test edildi | İçerik | Sonuç |
|---|---|---|
| C birim testleri | Altı algoritma için: kitap örneği, boş kuyruk, tek istek, tekrarlanan istek, kafayla aynı silindir, min ve max sınırdaki istekler, LEFT ve RIGHT yönleri, sınır noktasının tekrarlanmaması, girdinin değişmemesi, geçersiz girdiler. Ayrıca sayı okuma ve komut satırı argümanları | **84 test, 508 kontrol, 0 hata** |
| `disksim` programı (uçtan uca) | Programı gerçekten çalıştırıp çıktısını ve exit kodunu kontrol etme | **8 test, 40 kontrol, 0 hata** |
| Sunucu | API uç noktaları; motor çökerse, geç kalırsa ya da anlamsız çıktı verirse doğru HTTP kodunun dönmesi; girdi kontrolü | **32 test geçti** |
| Rastgele girdi testleri | 150 rastgele girdide altı algoritmanın sağlaması gereken kurallar | **2 test geçti** (sunucu tarafında toplam 34) |
| Arayüz | Headless Chrome ile ekranları gerçekten kullanma: sonuç değerleri, adım kaydırıcısı, karşılaştırma, Öğren sayfası, tema, telefon genişliği, konsol hataları | **20 kontrol, 0 hata** |

Testlerde sadece toplam hareketi kontrol etmedim. Servis sırasını, yoldaki her noktanın silindirini, türünü ve `jump` bilgisini, adım mesafelerini ve ortalamayı da kontrol ettim. Her C testinin sonunda bellekte açık blok kalıp kalmadığına da bakılıyor.

Rastgele girdi testlerinde (`server/tests/invariants.test.js`) algoritmaları JavaScript'te yeniden yazmadım. Bunun yerine her sonucun sağlaması gereken kuralları kontrol ettim:
- Her istek bir kez servis edilmeli.
- Adımların toplamı toplam harekete eşit olmalı.
- FCFS geliş sırasını korumalı.
- SSTF her adımda kalanlar içinden en yakını seçmeli.
- LOOK ve C-LOOK sınıra gitmemeli.
- SCAN ve LOOK en fazla bir kez yön değiştirmeli, C-SCAN ve C-LOOK hiç değiştirmemeli.
- LOOK ≤ SCAN ve C-LOOK ≤ C-SCAN olmalı.

**Testlerin gerçekten hata yakaladığını nasıl kontrol ettim:** Hiç başarısız olmayan bir test, gerçekten bir şeyi test edip etmediğini göstermez. Bu yüzden motorun bilerek bozulmuş bir kopyasını derledim; bu kopyada LOOK yerine SCAN çalışıyor. Bu kopyayla:
- Rastgele girdi testi başarısız oldu.
- Arayüz testi 20 kontrolden 2'sinde başarısız oldu ve 1 koduyla çıktı.

Test çatısını da aynı yöntemle denedim. FCFS testindeki beklenen toplamı bilerek 641 yaptığımda test, hatayı dosya adı ve satır numarasıyla gösterdi.

## 12. Sonuç ve Değerlendirme

Bu projede altı disk zamanlama algoritmasını C11 ile yazdım. Hepsi ortak bir girdi ve çıktı yapısı kullanıyor. Kafanın hareketini adım adım gösteren ve algoritmaları karşılaştıran bir web arayüzü hazırladım; ayrıca bir öğrenme bölümü ekledim.

**Öğrendiklerim:**
1. Toplam hareket açısından FCFS açık ara en kötüsü. SSTF ortalamada en iyisi ama optimal değil; LOOK birçok durumda onunla aynı ya da ondan iyi sonuç veriyor.
2. LOOK ve C-LOOK, SCAN ve C-SCAN'in gereksiz sınır hareketini kaldırdığı için hiçbir zaman onlardan kötü değil.
3. C-SCAN ve C-LOOK daha fazla hareket ediyor ama daha adil. Hangi algoritmanın "en iyi" olduğu, yalnızca toplam harekete mi yoksa bekleme süresine mi baktığımıza göre değişiyor.
4. Gerçek işletim sistemleri bu yüzden sadece hareketi değil isteklerin ne kadar beklediğini de dikkate alıyor. Linux'taki mq-deadline istekleri sektör sırasıyla tek yönde servis ediyor, bu yönüyle C-LOOK'a benziyor. Ama her isteğe bir de son süre veriyor: kaynak kodundaki varsayılanlar okuma için 0,5 s, yazma için 5 s. BFQ ise adaleti süreçler arasında sağlıyor. NVMe SSD'lerde mekanik kafa olmadığı için Red Hat hiç sıralama yapmayan `none` zamanlayıcısını varsayılan yapıyor; bu da aslında FCFS. Sabit disklerin kendisi de NCQ ile istekleri dönme konumunu hesaba katarak yeniden sıralıyor; bu yöntem SSTF'nin genelleşmiş bir hali.

**Eksik kalanlar:**
- Kuyruk en başta belli olduğu için SSTF'nin starvation sorununu sadece özel olarak hazırladığım bir örnekle gösterebildim. Bir isteğin geliş sırasına göre kaç sıra geriye kaldığını da ölçtüm. Ancak bu ölçü, statik kuyrukta FCFS dışındaki algoritmaları birbirinden ayırmadı: 100 isteklik denemelerde hepsi ortalama 86–89 sıra çıktı. Starvation'ı gerçekten ölçmek için isteklerin zaman içinde gelmesini simüle etmek gerekiyor.
- Dönme gecikmesini ve aktarım süresini hesaba katmadım; sadece seek mesafesine baktım.
- SCAN'in sınıra ne zaman gideceği ve dairesel dönüşün toplama eklenip eklenmeyeceği kaynaktan kaynağa değişiyor. Ben kendi kararlarımı ADR-0001'e yazdım; başka kurallarla bazı sayılar farklı çıkabilir.

**İleride eklemek istediklerim:**
- İsteklerin zamanla geldiği bir simülasyon ve her isteğin bekleme süresinin ölçülmesi.
- Deadline tabanlı bir zamanlayıcı.
- Dönme gecikmesini de içeren bir zaman modeli.

---

*Kaynaklar:*
- A. Silberschatz, P. B. Galvin, G. Gagne, *Operating System Concepts*, 10. baskı, Wiley, 2018 — Bölüm 11 (Mass-Storage Structure).
- Linux kernel belgeleri: [Switching Scheduler](https://docs.kernel.org/block/switching-sched.html), [Deadline IO scheduler](https://docs.kernel.org/block/deadline-iosched.html), [BFQ](https://docs.kernel.org/block/bfq-iosched.html), [Kyber](https://docs.kernel.org/block/kyber-iosched.html); kaynak kodu [block/mq-deadline.c](https://github.com/torvalds/linux/blob/master/block/mq-deadline.c).
- Red Hat Enterprise Linux 9, [Setting the disk scheduler](https://docs.redhat.com/en/documentation/red_hat_enterprise_linux/9/html/monitoring_and_managing_system_status_and_performance/setting-the-disk-scheduler_monitoring-and-managing-system-status-and-performance).
- Wikipedia, [Native Command Queuing](https://en.wikipedia.org/wiki/Native_Command_Queuing).
*Ana sayfadaki fotoğraf:* "Hard disk head", Andrew Magill, CC BY 2.0, Wikimedia Commons.
*Proje kararları:* `docs/adr/0001` – `0003`.
