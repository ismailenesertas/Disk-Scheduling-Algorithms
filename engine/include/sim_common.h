#ifndef SIM_COMMON_H
#define SIM_COMMON_H

#include "disk_types.h"

// Bütün algoritmaların sonucu doldurmak için kullandığı ortak fonksiyonlar.
// Diziye doğrudan yazmak yerine bunları kullanıyoruz ki sınır kontrolü
// tek yerde olsun.

void result_reset(SimulationResult *r);
SimStatus result_init(SimulationResult *r, AlgorithmId alg, const DiskConfig *cfg);
void result_free(SimulationResult *r);

// İsteği servis eder: service_order'a ve head_path'e ekler
SimStatus result_serve(SimulationResult *r, int cylinder, bool jump);

// Kafayı disk sınırına götürür. Kafa zaten oradaysa nokta eklemez.
SimStatus result_move_to_boundary(SimulationResult *r, int cylinder, bool jump);

int result_current_head(const SimulationResult *r);

#endif
