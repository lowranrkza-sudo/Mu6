#pragma once
#include <string.h>
#include <strings.h>
#include <ctype.h>

#ifdef __cplusplus
extern "C" {
#endif

static inline unsigned char* _mbschr(const unsigned char* s, unsigned int c) {
    return (unsigned char*)strchr((const char*)s, (int)c);
}
static inline unsigned char* _mbsrchr(const unsigned char* s, unsigned int c) {
    return (unsigned char*)strrchr((const char*)s, (int)c);
}
static inline unsigned char* _mbsstr(const unsigned char* s1, const unsigned char* s2) {
    return (unsigned char*)strstr((const char*)s1, (const char*)s2);
}
static inline int _mbscmp(const unsigned char* s1, const unsigned char* s2) {
    return strcmp((const char*)s1, (const char*)s2);
}
static inline int _mbsicmp(const unsigned char* s1, const unsigned char* s2) {
    return strcasecmp((const char*)s1, (const char*)s2);
}
static inline size_t _mbslen(const unsigned char* s) {
    return strlen((const char*)s);
}
static inline unsigned char* _mbscpy(unsigned char* dst, const unsigned char* src) {
    return (unsigned char*)strcpy((char*)dst, (const char*)src);
}
static inline unsigned char* _mbsncpy(unsigned char* dst, const unsigned char* src, size_t n) {
    return (unsigned char*)strncpy((char*)dst, (const char*)src, n);
}
static inline unsigned char* _mbscat(unsigned char* dst, const unsigned char* src) {
    return (unsigned char*)strcat((char*)dst, (const char*)src);
}
static inline unsigned char* _mbslwr(unsigned char* s) {
    for (unsigned char* p = s; *p; ++p) *p = (unsigned char)tolower(*p);
    return s;
}
static inline unsigned char* _mbsupr(unsigned char* s) {
    for (unsigned char* p = s; *p; ++p) *p = (unsigned char)toupper(*p);
    return s;
}

#ifdef __cplusplus
}
#endif
