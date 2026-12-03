/*
 * disk_types.h — Simülasyon motorunun ortak veri yapıları.
 *
 * Bu dosyadaki tipler motorun "sözleşmesi"dir: altı algoritmanın hepsi aynı
 * girdiyi (DiskConfig) alır ve aynı çıktıyı (SimulationResult) üretir.
 * Böylece algoritmalar birbirinin yerine takılabilir ve aynı testlerle
 * karşılaştırılabilir.
 */
#ifndef DISK_TYPES_H
#define DISK_TYPES_H

#include <stdbool.h>
#include <stddef.h>

/* Girdi limitleri: hem güvenlik hem de taşma (overflow) analizi için.
 * En kötü toplam hareket ≈ (MAX_REQUESTS + 2) * MAX_CYLINDER ≈ 1e9.
 * Bu değer 32-bit int sınırına (2.1e9) yakın olduğu için toplam
 * hareket long long ile tutulur. */
#define DISKSIM_MAX_REQUESTS 1000
#define DISKSIM_MAX_CYLINDER 1000000

/* Disk kafasının başlangıç hareket yönü.
 * LEFT  = silindir numarası azalan yön (0'a doğru)
 * RIGHT = silindir numarası artan yön (max'a doğru) */
typedef enum {
    DIR_LEFT = 0,
    DIR_RIGHT = 1
} Direction;

/* ALG_COUNT bir algoritma değildir; enum'daki eleman sayısını verir.
 * "ALL" modunda for (i = 0; i < ALG_COUNT; i++) döngüsü için kullanılır. */
typedef enum {
    ALG_FCFS = 0,
    ALG_SSTF,
    ALG_SCAN,
    ALG_CSCAN,
    ALG_LOOK,
    ALG_CLOOK,
    ALG_COUNT
} AlgorithmId;

/* Kafa yolundaki bir noktanın anlamı:
 * PT_START    : kafanın başlangıç konumu (servis değildir)
 * PT_REQUEST  : bir isteğin servis edildiği silindir
 * PT_BOUNDARY : fiziksel disk sınırı (min veya max); istek değildir */
typedef enum {
    PT_START = 0,
    PT_REQUEST,
    PT_BOUNDARY
} PathPointType;

/* Fonksiyon dönüş durumları. Değerler bilinçli olarak CLI exit
 * kodlarıyla aynıdır (0/1/2/3), böylece main() doğrudan döndürebilir. */
typedef enum {
    SIM_OK = 0,
    SIM_ERR_INPUT = 1,
    SIM_ERR_MEMORY = 2,
    SIM_ERR_INTERNAL = 3
} SimStatus;

/* Simülasyon girdisi.
 * requests 'const' işaretçidir: algoritmalar kullanıcının kuyruğunu
 * DEĞİŞTİRMEZ. (Örn. SCAN sıralama yapacaksa kendi kopyasını sıralar;
 * aksi halde FCFS'nin ihtiyaç duyduğu geliş sırası bozulurdu.) */
typedef struct {
    int min_cylinder;
    int max_cylinder;
    int initial_head;
    Direction direction;
    const int *requests;
    size_t request_count;
} DiskConfig;

/* Kafa yolundaki tek bir nokta.
 * jump == true: kafa BU NOKTAYA dairesel dönüşle (C-SCAN / C-LOOK)
 * gelmiştir. Grafikte bu noktaya giden segment kesikli çizilir. */
typedef struct {
    int cylinder;
    PathPointType type;
    bool jump;
} PathPoint;

/* Simülasyon çıktısı. Bellek sahibi bu yapıdır: result_free() ile
 * serbest bırakılmalıdır.
 *
 * *_capacity alanları dizi sınır kontrolü içindir: hiçbir yazma işlemi
 * ayrılan kapasitenin dışına çıkamaz (bkz. sim_common.c). */
typedef struct {
    AlgorithmId algorithm;

    int *service_order;          /* istekler hangi sırayla servis edildi */
    size_t service_count;
    size_t service_capacity;

    PathPoint *head_path;        /* başlangıç + istekler + sınır noktaları */
    size_t path_count;
    size_t path_capacity;

    long long total_head_movement;   /* ardışık noktalar arası |fark| toplamı */
    double average_head_movement;    /* total / service_count (0 ise 0.0) */
} SimulationResult;

#endif /* DISK_TYPES_H */
