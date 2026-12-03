/*
 * fcfs.c — First Come, First Served disk zamanlaması.
 *
 * Fikir: İstekler disk kuyruğuna geldikleri sırayla servis edilir.
 * Kafanın konumu veya yönü seçim üzerinde HİÇBİR etkiye sahip değildir;
 * bu yüzden cfg->direction yok sayılır.
 *
 * Zaman karmaşıklığı: O(n)  — her istek bir kez ziyaret edilir.
 * Alan karmaşıklığı : O(n)  — service_order ve head_path dizileri.
 */
#include "algorithms.h"

#include "metrics.h"
#include "sim_common.h"
#include "validation.h"

SimStatus run_fcfs(const DiskConfig *cfg, SimulationResult *out)
{
    if (out == NULL) {
        return SIM_ERR_INPUT;
    }
    /* Hata yollarında out'un tanımlı (sıfır) bir durumda olmasını
     * garanti etmek için ilk iş sıfırlıyoruz. */
    result_reset(out);

    SimStatus st = validate_config(cfg);
    if (st != SIM_OK) {
        return st;
    }

    st = result_init(out, ALG_FCFS, cfg);   /* yol = [START] */
    if (st != SIM_OK) {
        return st;
    }

    /* Algoritmanın tamamı bu döngüdür: kuyruğu baştan sona yürü. */
    for (size_t i = 0; i < cfg->request_count; i++) {
        st = result_serve(out, cfg->requests[i], false);
        if (st != SIM_OK) {
            result_free(out);   /* güvenli temizlik */
            return st;
        }
    }

    metrics_finalize(out);   /* toplam ve ortalama hareket */
    return SIM_OK;
}
