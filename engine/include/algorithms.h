#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include "disk_types.h"

// Hepsi aynı şekilde çalışır: başarılıysa SIM_OK döner ve out doldurulur
// (sonra result_free ile bırakılmalı). Hata olursa out boş kalır.
SimStatus run_fcfs(const DiskConfig *cfg, SimulationResult *out);
SimStatus run_sstf(const DiskConfig *cfg, SimulationResult *out);
SimStatus run_scan(const DiskConfig *cfg, SimulationResult *out);
SimStatus run_cscan(const DiskConfig *cfg, SimulationResult *out);
SimStatus run_look(const DiskConfig *cfg, SimulationResult *out);
SimStatus run_clook(const DiskConfig *cfg, SimulationResult *out);

#endif
