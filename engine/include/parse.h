#ifndef PARSE_H
#define PARSE_H

#include <stdbool.h>

#include "disk_types.h"

// Komut satırından gelen metinleri sayıya / enum'a çeviren fonksiyonlar.

// "53", "-5", "+7" gibi tam sayıları kabul eder. "12a", "", " 5", taşan
// sayılar reddedilir.
bool parse_int(const char *text, int *value);

// "98,183,37" -> {98, 183, 37}. Boş metin = boş kuyruk (list NULL, count 0).
// Başarılıysa *list sim_free ile bırakılmalı.
SimStatus parse_request_list(const char *text, int **list, size_t *count);

// "LEFT" / "RIGHT" (büyük-küçük harf fark etmez)
bool parse_direction(const char *text, Direction *dir);

bool text_equals_ignore_case(const char *a, const char *b);

#endif
