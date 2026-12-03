/*
 * validation.h — DiskConfig doğrulaması.
 *
 * Her algoritma hesaplamaya başlamadan önce validate_config() çağırır.
 * C motoru "asıl otorite"dir: Node.js de doğrulama yapsa bile CLI tek
 * başına çalıştırıldığında geçersiz girdiye karşı güvenli olmalıdır.
 * (A6'da komut satırı metinlerini sayıya çeviren ayrıştırıcı eklenecek.)
 */
#ifndef VALIDATION_H
#define VALIDATION_H

#include "disk_types.h"

/* Kurallar:
 *  - cfg NULL olamaz
 *  - 0 <= min_cylinder < max_cylinder <= DISKSIM_MAX_CYLINDER
 *  - min_cylinder <= initial_head <= max_cylinder
 *  - direction DIR_LEFT veya DIR_RIGHT
 *  - request_count <= DISKSIM_MAX_REQUESTS
 *  - request_count > 0 ise requests NULL olamaz
 *  - her istek [min_cylinder, max_cylinder] içinde
 * Geçerliyse SIM_OK, değilse SIM_ERR_INPUT döner. */
SimStatus validate_config(const DiskConfig *cfg);

#endif /* VALIDATION_H */
