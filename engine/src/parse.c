#include "parse.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "sim_alloc.h"

bool parse_int(const char *text, int *value) {
    if (text == NULL || value == NULL || text[0] == '\0')
        return false;

    // strtoll baştaki boşlukları sessizce atlıyor, biz kabul etmiyoruz
    if (!isdigit((unsigned char)text[0]) && text[0] != '-' && text[0] != '+')
        return false;

    // Windows'ta long 32 bit olduğu için long long ile okuyup sonra
    // int aralığını kendimiz kontrol ediyoruz
    errno = 0;
    char *end;
    long long v = strtoll(text, &end, 10);

    if (end == text || *end != '\0')   // hiç rakam yok ya da sonda çöp var
        return false;
    if (errno == ERANGE || v < INT_MIN || v > INT_MAX)
        return false;

    *value = (int)v;
    return true;
}

static bool is_blank(const char *text) {
    for (const char *p = text; *p != '\0'; p++)
        if (!isspace((unsigned char)*p))
            return false;
    return true;
}

SimStatus parse_request_list(const char *text, int **list, size_t *count) {
    if (list == NULL || count == NULL)
        return SIM_ERR_INPUT;
    *list = NULL;
    *count = 0;

    if (text == NULL)
        return SIM_ERR_INPUT;
    if (is_blank(text))
        return SIM_OK;   // boş kuyruk geçerli

    // eleman sayısı = virgül sayısı + 1
    size_t n = 1;
    for (const char *p = text; *p != '\0'; p++)
        if (*p == ',')
            n++;

    if (n > MAX_REQUESTS)
        return SIM_ERR_INPUT;

    int *arr = sim_calloc(n, sizeof(int));
    if (arr == NULL)
        return SIM_ERR_MEMORY;

    const char *p = text;
    for (size_t i = 0; i < n; i++) {
        const char *end = strchr(p, ',');
        if (end == NULL)
            end = p + strlen(p);

        // " 98 " gibi elemanların etrafındaki boşlukları at
        const char *start = p;
        while (start < end && isspace((unsigned char)*start))
            start++;
        const char *stop = end;
        while (stop > start && isspace((unsigned char)stop[-1]))
            stop--;

        size_t len = (size_t)(stop - start);
        char buf[16];
        if (len == 0 || len >= sizeof(buf)) {   // "1,,2" veya çok uzun sayı
            sim_free(arr);
            return SIM_ERR_INPUT;
        }
        memcpy(buf, start, len);
        buf[len] = '\0';

        if (!parse_int(buf, &arr[i])) {
            sim_free(arr);
            return SIM_ERR_INPUT;
        }

        p = (*end == ',') ? end + 1 : end;
    }

    *list = arr;
    *count = n;
    return SIM_OK;
}

bool text_equals_ignore_case(const char *a, const char *b) {
    if (a == NULL || b == NULL)
        return false;
    while (*a != '\0' && *b != '\0') {
        if (toupper((unsigned char)*a) != toupper((unsigned char)*b))
            return false;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

bool parse_direction(const char *text, Direction *dir) {
    if (dir == NULL)
        return false;
    if (text_equals_ignore_case(text, "LEFT")) {
        *dir = DIR_LEFT;
        return true;
    }
    if (text_equals_ignore_case(text, "RIGHT")) {
        *dir = DIR_RIGHT;
        return true;
    }
    return false;
}
