# Sözlü Mülakat Soruları (çalışma notu)

Her algoritmadan sonra eklenen sorular. Cevapları kendi cümlelerimle yazacağım.

## FCFS

1. FCFS'de starvation neden imkânsız? "Kuyruk" ve "sınırlı bekleme" (bounded waiting) kavramlarıyla açıkla. Bu iyi özelliğin karşılığında hangi performans ölçütünden fedakârlık ediyoruz?
2. Standart örnekte 183 → 37 adımı 146 silindir. Kuyruk sırasını değiştirmeden, sadece başlangıç kafa konumunu değiştirerek toplam hareket düşürülebilir mi? FCFS'de toplam hareketi neler belirler?
3. `requests` neden `const int *`? `const` olmasaydı ve SCAN kullanıcının dizisini yerinde sıralasaydı, aynı girdiyle sonra çalışan FCFS ne sonuç verirdi? "ALL" karşılaştırma modu nasıl bozulurdu?

Cevaplarım:
-

## SSTF

1. SSTF neden starvation'a yol açabilir? `test_far_request_waits` testindeki 0 isteği üzerinden anlat. Gerçek bir işletim sisteminde bu sorunu çözmek için ne yapılabilir (ipucu: aging / deadline)?
2. SSTF optimal mi? Yani her zaman en az toplam kafa hareketini mi verir? Neden açgözlü (greedy) bir algoritma olarak adlandırılır? Mümkünse SSTF'nin optimal olmadığı küçük bir örnek bul.
3. Kodda servis edilen istek `pending[best] = pending[remaining - 1]` ile siliniyor. Bu yöntem dizinin sırasını bozuyor. Bu neden sonucu değiştirmiyor? Eşitlik kuralı "ilk gelen önce" olsaydı yine aynı yöntemi kullanabilir miydik?

Cevaplarım:
-

## SCAN

1. SCAN'e neden "asansör algoritması" deniyor? SSTF'deki starvation sorununu nasıl çözüyor? Bir isteğin en fazla ne kadar bekleyeceğini disk boyutu cinsinden söyle.
2. Standart örnekte RIGHT yönünde toplam 331, LEFT yönünde 236. Aynı kuyrukta yön seçimi neden bu kadar fark yaratıyor? Hangi yönün daha iyi olacağını kuyruğa bakarak önceden tahmin edebilir misin?
3. Kodda geri dönüş döngüsü `for (i = k; i > 0; i--) serve(sorted[i - 1])` şeklinde yazıldı. Neden `for (i = k - 1; i >= 0; i--)` yazılmadı? `size_t` ile ikinci yazım ne olurdu?

Cevaplarım:
-

## C-SCAN

1. C-SCAN, SCAN'e göre daha fazla toplam hareket yapıyor (standart örnekte 382 ve 331). Buna rağmen neden tercih edilebilir? "Bekleme süresinin tekdüzeliği" (uniform wait time) kavramıyla açıkla.
2. 199'dan 0'a dönüş sırasında hiçbir istek servis edilmiyor. Bu dönüşü toplam harekete dahil etmek doğru mu? Gerçek bir diskte bu hareket, normal seek hareketinden nasıl farklı olabilir?
3. Kafa 53'te ve yön RIGHT iken, kuyrukta sadece 0 ve 100 varsa yol nedir (`test_request_at_min_after_jump`)? Neden 0 için ayrı bir BOUNDARY noktası eklemedik?

Cevaplarım:
-

## LOOK

1. LOOK, SCAN'e göre neden daha az hareket yapar? Standart örnekte (RIGHT) aradaki 32 silindirlik fark (331 ve 299) tam olarak nereden geliyor?
2. Kafa 53'te, yön RIGHT ve kuyrukta sadece 10 varsa SCAN 335, LOOK 43 hareket yapıyor. Bizim "sadece gerekirse sınıra git" kuralımızda hangi durumda SCAN ile LOOK aynı sonucu verir?
3. LOOK'u gerçekleştirmek için disk kafasının (veya sürücünün) hangi bilgiye sahip olması gerekir? SCAN bu bilgi olmadan da çalışabilir mi? Bu açıdan LOOK neden "bakarak" ilerleyen bir algoritmadır?

Cevaplarım:
-

## C-LOOK

1. Standart örnekte C-LOOK RIGHT 322, C-SCAN RIGHT 382 yapıyor. 60 silindirlik farkı adım adım açıkla (sınıra gidiş + atlama + dönüş sonrası).
2. C-LOOK'ta atlama noktası neden `PT_BOUNDARY` değil de `PT_REQUEST` + `jump=true`? Grafikte bu atlama nasıl görünmeli ve neden?
3. Altı algoritmayı standart örnekte (RIGHT) toplam harekete göre sırala: FCFS 640, SSTF 236, SCAN 331, C-SCAN 382, LOOK 299, C-LOOK 322. En az hareket yapan SSTF olduğu halde gerçek işletim sistemleri neden genellikle SCAN/LOOK türevlerini (veya deadline tabanlı zamanlayıcıları) tercih eder?

Cevaplarım:
-

## Girdi ayrıştırma ve CLI

1. `parse_int` neden `atoi` yerine `strtoll` kullanıyor? `atoi("12a")` ve `atoi("99999999999")` ne döndürür? Bu girdileri nasıl yakalıyoruz? Neden `strtol` değil de `strtoll` seçtik (ipucu: Windows'ta `long` kaç bit)?
2. Node.js de girdiyi doğrulayacak. O halde C motorunda neden tekrar doğrulama yapıyoruz? "Defense in depth" ve "motor tek başına da kullanılabilir" açılarından açıkla.
3. Motor sonucu neden stdout'a JSON olarak yazıyor ve durumu neden exit koduyla bildiriyor? Node tarafında `exec("disksim " + girdi)` yerine neden `execFile(yol, [argümanlar])` kullanmalıyız? Kullanıcı istek listesine `1,2 & del *.*` yazarsa iki yöntemde ne olur?

Cevaplarım:
-

## Backend (Node.js / Express)

1. Backend her istekte yeni bir `disksim` süreci (process) başlatıyor. İşletim sistemi açısından `execFile` çağrıldığında neler olur (fork/exec veya CreateProcess, pipe, exit status)? Bu yaklaşımın maliyeti nedir ve bu projede neden kabul edilebilir?
2. Motor exit 1 döndürdüğünde 400, zaman aşımında 504, anlamsız çıktı ürettiğinde 502 dönüyoruz. 4xx ve 5xx arasındaki fark nedir? 502 ile 504'ün farkı nedir?
3. Node'un `execFile` callback'i asenkron çalışıyor. Motor 5 saniye boyunca çalışırken sunucu diğer isteklere cevap verebilir mi? Node'un olay döngüsü (event loop) ile çocuk süreç (child process) ilişkisini açıkla.

Cevaplarım:
-

## Arayüz ve görselleştirme

1. Kafa hareket grafiğinde neden y ekseni "adım" ve aşağı doğru akıyor? Aynı veriyi x = adım, y = silindir şeklinde çizseydik ne değişirdi? Ders kitabındaki diyagramla karşılaştır.
2. C-SCAN'deki 199 → 0 dönüşü grafikte neden kesikli çiziliyor? Bu çizgi olmasaydı toplam hareketteki 199 silindirlik farkı grafikten nasıl açıklardın?
3. Arayüz neden hiç hesaplama yapmıyor? "Sırayı tahmin et" alıştırmasının doğru cevabını JavaScript'te hesaplasaydık hangi riskler doğardı (iki ayrı uygulama, tutarsızlık, test)?

Cevaplarım:
-

## Sektörde kullanım

1. NVMe SSD'lerde Linux neden hiç sıralama yapmayan `none` zamanlayıcısını kullanıyor? Bu, ders kitabındaki algoritmaların artık gereksiz olduğu anlamına mı geliyor?
2. mq-deadline, SCAN ailesindeki sıralı servisi her isteğe verilen bir son süreyle birleştiriyor (okuma 0,5 s, yazma 5 s). Son süre olmasaydı hangi sorun ortaya çıkardı?
3. İşletim sistemi istekleri sıraladıktan sonra disk de NCQ ile kendi içinde yeniden sıralıyor. Neden iki katman var? Disk, işletim sisteminin bilmediği neyi biliyor?

Cevaplarım:
-

## Test stratejisi

1. Birim testleri belirli örnekleri kontrol ediyor (ör. SCAN RIGHT = 331). Değişmezlik testleri (`invariants.test.js`) ise 150 rastgele girdide kuralları kontrol ediyor (ör. "LOOK ≤ SCAN", "C-SCAN hiç yön değiştirmez"). İki yaklaşım birbirini nasıl tamamlıyor? Hangisi hangi tür hatayı daha iyi yakalar?
2. Rastgele girdiler neden sabit tohumlu (seed = 2027) bir üreteçten geliyor? `Math.random()` kullansaydık bir test başarısız olduğunda ne sorun yaşardık?
3. Testlerimizin gerçekten hata yakalayabildiğini nasıl kanıtladık? (İpucu: LOOK yerine SCAN çalıştıran "mutant" motor.) Hiç başarısız olmayan bir testin neden tek başına güven vermediğini açıkla.

Cevaplarım:
-
