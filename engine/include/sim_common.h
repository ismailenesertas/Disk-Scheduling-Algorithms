/*
 * sim_common.h — Tüm algoritmaların paylaştığı SimulationResult
 * yardımcıları. Algoritmalar head_path / service_order dizilerine
 * DOĞRUDAN yazmaz; bu fonksiyonlar üzerinden yazar. Böylece sınır
 * kontrolü ve "tekrarlanan sınır noktası" kuralı tek bir yerde uygulanır.
 */
#ifndef SIM_COMMON_H
#define SIM_COMMON_H

#include "disk_types.h"

/* Sonucu sıfırlar (tüm işaretçiler NULL). Hata yollarında result_free'nin
 * güvenle çağrılabilmesi için her algoritma ilk iş bunu yapar. */
void result_reset(SimulationResult *r);

/* Dizileri ayırır ve başlangıç noktasını (PT_START) yola ekler.
 * Kapasiteler: service = request_count, path = request_count + 3
 * (start + her istek + en fazla 2 sınır noktası). */
SimStatus result_init(SimulationResult *r, AlgorithmId alg, const DiskConfig *cfg);

/* Ayrılan tüm belleği bırakır ve yapıyı sıfırlar. NULL'a ve zaten
 * sıfırlanmış yapıya karşı güvenlidir (iki kez çağrılabilir). */
void result_free(SimulationResult *r);

/* Bir isteği servis eder: service_order'a ekler ve yola PT_REQUEST
 * noktası koyar. jump == true ise kafa bu isteğe dairesel geçişle
 * gelmiştir (C-LOOK). */
SimStatus result_serve(SimulationResult *r, int cylinder, bool jump);

/* Kafayı fiziksel sınıra götürür (PT_BOUNDARY). Kafa zaten o silindirde
 * ise ve bu bir dairesel geçiş değilse nokta EKLENMEZ (gereksiz tekrar
 * önlenir; örn. son istek 199'daysa ikinci bir 199 noktası olmaz). */
SimStatus result_move_to_boundary(SimulationResult *r, int cylinder, bool jump);

/* Kafanın şu anki konumu (yoldaki son nokta). */
int result_current_head(const SimulationResult *r);

#endif /* SIM_COMMON_H */
