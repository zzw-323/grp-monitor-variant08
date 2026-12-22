/**
 * @file util.h
 * @brief Вспомогательные функции разбора и диагностики.
 */
#ifndef GRP_UTIL_H
#define GRP_UTIL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Записать сообщение об ошибке в буфер (безопасно для NULL и errsz == 0). */
void grp_set_error(char *err, size_t errsz, const char *format, ...);

/** Удалить пробельные символы в начале и конце строки. Возвращает text. */
char *grp_trim(char *text);

/** Строгий разбор числа с плавающей точкой (вся строка должна быть числом). */
bool grp_parse_double(const char *text, double *out);

/** Строгий разбор беззнакового 32-битного целого. */
bool grp_parse_u32(const char *text, uint32_t *out);

/** Строгий разбор беззнакового размера (size_t). */
bool grp_parse_size(const char *text, size_t *out);

/** Разбор логического значения: true/false, 1/0, yes/no, on/off, да/нет. */
bool grp_parse_bool(const char *text, bool *out);

/** Регистронезависимое сравнение ASCII-строк. */
bool grp_str_ieq(const char *left, const char *right);

#ifdef __cplusplus
}
#endif

#endif /* GRP_UTIL_H */
