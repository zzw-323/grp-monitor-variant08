/**
 * @file util.cpp
 * @brief Реализация вспомогательных функций разбора.
 */
#include "grp/util.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void grp_set_error(char *err, size_t errsz, const char *format, ...)
{
    va_list args;

    if (err == NULL || errsz == 0) {
        return;
    }

    va_start(args, format);
    (void)vsnprintf(err, errsz, format, args);
    va_end(args);
}

char *grp_trim(char *text)
{
    char *start;
    char *end;

    if (text == NULL) {
        return NULL;
    }

    start = text;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        ++start;
    }

    if (*start == '\0') {
        if (start != text) {
            memmove(text, start, 1);
        }
        return text;
    }

    end = start + strlen(start);
    while (end > start && isspace((unsigned char)end[-1])) {
        --end;
    }
    *end = '\0';

    if (start != text) {
        memmove(text, start, (size_t)(end - start) + 1U);
    }
    return text;
}

bool grp_str_ieq(const char *left, const char *right)
{
    unsigned char a;
    unsigned char b;

    if (left == NULL || right == NULL) {
        return false;
    }

    while (*left != '\0' && *right != '\0') {
        a = (unsigned char)tolower((unsigned char)*left);
        b = (unsigned char)tolower((unsigned char)*right);
        if (a != b) {
            return false;
        }
        ++left;
        ++right;
    }
    return *left == '\0' && *right == '\0';
}

bool grp_parse_double(const char *text, double *out)
{
    char *end = NULL;
    double value;

    if (text == NULL || out == NULL || *text == '\0') {
        return false;
    }

    errno = 0;
    value = strtod(text, &end);
    if (end == text || *end != '\0' || errno == ERANGE || !isfinite(value)) {
        return false;
    }
    *out = value;
    return true;
}

bool grp_parse_u32(const char *text, uint32_t *out)
{
    char *end = NULL;
    unsigned long long value;

    if (text == NULL || out == NULL || *text == '\0' || *text == '-') {
        return false;
    }

    errno = 0;
    value = strtoull(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE || value > UINT32_MAX) {
        return false;
    }
    *out = (uint32_t)value;
    return true;
}

bool grp_parse_size(const char *text, size_t *out)
{
    char *end = NULL;
    unsigned long long value;

    if (text == NULL || out == NULL || *text == '\0' || *text == '-') {
        return false;
    }

    errno = 0;
    value = strtoull(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE || value > (unsigned long long)SIZE_MAX) {
        return false;
    }
    *out = (size_t)value;
    return true;
}

bool grp_parse_bool(const char *text, bool *out)
{
    if (text == NULL || out == NULL) {
        return false;
    }

    if (grp_str_ieq(text, "true") || grp_str_ieq(text, "1") ||
        grp_str_ieq(text, "yes") || grp_str_ieq(text, "on") ||
        strcmp(text, "да") == 0) {
        *out = true;
        return true;
    }
    if (grp_str_ieq(text, "false") || grp_str_ieq(text, "0") ||
        grp_str_ieq(text, "no") || grp_str_ieq(text, "off") ||
        strcmp(text, "нет") == 0) {
        *out = false;
        return true;
    }
    return false;
}
