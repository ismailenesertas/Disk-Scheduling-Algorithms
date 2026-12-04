# ADR-0002: REST API Sözleşmesi ve Hata Eşlemesi

- **Durum:** Kabul edildi
- **Tarih:** 2026-12-04

## Bağlam
Frontend, C motoruna doğrudan erişemez. Express sunucusu arada köprü görevi görür. Sunucu hiçbir zamanlama hesabı yapmaz. Görevleri şunlardır: girdiyi doğrulamak, `disksim` programını çalıştırmak ve sonucu aktarmak.

## Uç noktalar
| Metot | Yol | Gövde | Cevap |
|---|---|---|---|
| GET | `/api/algorithms` | – | `{status, algorithms: [{id, name, summary, usesDirection, time, space}]}` |
| POST | `/api/simulate` | `{min, max, head, direction?, requests, algorithm}` | `{status, input, result}` |
| POST | `/api/compare` | `{min, max, head, direction?, requests}` | `{status, input, results[6]}` |

- `result` ve `results[i]` alanları C motorunun JSON çıktısıyla birebir aynıdır: `algorithm`, `service_order`, `service_count`, `head_path`, `path_count`, `total_head_movement`, `average_head_movement`, `steps`.
- `direction` verilmezse `RIGHT` kabul edilir. Sayılar JSON'da gerçek tam sayı olmalıdır; `"53"` gibi metinler reddedilir.

## Motorun çağrılması
- `child_process.execFile` kullanılır ve argümanlar dizi olarak verilir. Shell çalıştırılmadığı için kullanıcı girdisi komut olarak yorumlanamaz.
- Zaman aşımı 5 saniyedir.
- `maxBuffer` 4 MiB'dir. Ölçülen en kötü durum (1000 istek, ALL) yaklaşık 780 KB olduğu için bu sınır yeterli pay bırakır.
- Motor yolu `engine/bin/disksim(.exe)` olarak belirlenir ve `DISKSIM_PATH` ortam değişkeniyle değiştirilebilir.

## Hata eşlemesi
| Durum | HTTP | `code` |
|---|---|---|
| Node doğrulaması başarısız (motor çalışmaz) | 400 | `VALIDATION_ERROR` |
| Bozuk JSON gövde | 400 | `INVALID_JSON` |
| Gövde > 100 KB | 413 | `PAYLOAD_TOO_LARGE` |
| Motor exit 1 | 400 | `INVALID_INPUT` |
| Motor exit 2 | 500 | `OUT_OF_MEMORY` |
| Motor exit 3 | 500 | `ENGINE_INTERNAL_ERROR` |
| Motor bulunamadı | 500 | `ENGINE_NOT_FOUND` |
| Zaman aşımı | 504 | `ENGINE_TIMEOUT` |
| Geçersiz JSON çıktı, beklenmeyen exit kodu, çok büyük çıktı | 502 | `ENGINE_BAD_OUTPUT` / `ENGINE_CRASHED` / `ENGINE_OUTPUT_TOO_LARGE` |

Tüm hata cevapları aynı şekle sahiptir: `{status: "error", code, message}`. Doğrulama hatalarında ek olarak `errors` dizisi bulunur.

## Sonuçlar
- Girdi iki katmanda doğrulanır: önce Node, sonra C. Motor tek başına da güvenli kalır.
- Sunucu yalnızca `127.0.0.1` adresini dinler, çünkü bu yerel bir simülasyon aracıdır.
