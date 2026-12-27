#include <3ds.h>
#include <curl/curl.h>
#include <malloc.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "updater.h"

#define BASE "https://github.com/joaorodri1111x-cell/StilyTapper/releases/latest/download/"
typedef struct { char *p; size_t cap, len; } Text;
typedef struct { Handle h; u64 off; } Cia;

static size_t to_text(char *d, size_t s, size_t n, void *u) {
    Text *t = u; size_t b = s * n;
    if (t->len + b >= t->cap) return 0;
    memcpy(t->p + t->len, d, b); t->len += b; t->p[t->len] = 0;
    return b;
}
static size_t to_cia(char *d, size_t s, size_t n, void *u) {
    Cia *c = u;
    if (n && s > SIZE_MAX / n) return 0;

    size_t size = s * n;
    size_t written = 0;
    while (written < size) {
        u32 done = 0;
        size_t chunk = size - written;
        if (chunk > 0x10000) chunk = 0x10000;
        if (R_FAILED(FSFILE_Write(c->h, &done, c->off, d + written, (u32)chunk, 0)) ||
            done == 0 || done > chunk)
            return 0;
        c->off += done;
        written += done;
    }
    return size;
}
static bool fetch(const char *url, curl_write_callback cb, void *u, long limit) {
    u32 *soc = memalign(0x1000, 0x100000);
    if (!soc) return false;
    if (R_FAILED(socInit(soc, 0x100000))) { free(soc); return false; }
    CURL *c = curl_easy_init();
    bool ok = false;
    if (c) {
        curl_easy_setopt(c, CURLOPT_URL, url);
        curl_easy_setopt(c, CURLOPT_CAINFO, "romfs:/cacert.pem");
        curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(c, CURLOPT_FAILONERROR, 1L);
        curl_easy_setopt(c, CURLOPT_USERAGENT, "StilyTapper");
        curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 6L);
        curl_easy_setopt(c, CURLOPT_TIMEOUT, limit);
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, cb);
        curl_easy_setopt(c, CURLOPT_WRITEDATA, u);
        ok = curl_easy_perform(c) == CURLE_OK;
        curl_easy_cleanup(c);
    }
    socExit(); free(soc);
    return ok;
}
static bool parse_version(const char *version, u32 parsed[3]) {
    const char *p = version;
    for (int i = 0; i < 3; i++) {
        if (*p < '0' || *p > '9') return false;
        u32 value = 0;
        do {
            u32 digit = (u32)(*p - '0');
            if (value > (UINT32_MAX - digit) / 10) return false;
            value = value * 10 + digit;
            p++;
        } while (*p >= '0' && *p <= '9');
        parsed[i] = value;
        if (i < 2) {
            if (*p++ != '.') return false;
        } else if (*p != 0) {
            return false;
        }
    }
    return true;
}

UpdateCheckResult update_check(char *latest, size_t size) {
    if (!latest || size == 0) return UPDATE_CHECK_FAILED;
    Text t = { latest, size, 0 };
    latest[0] = 0;
    if (!fetch(BASE "version.txt", to_text, &t, 8L)) return UPDATE_CHECK_FAILED;
    latest[strcspn(latest, "\r\n ")] = 0;

    u32 remote[3], current[3];
    if (!parse_version(latest, remote) || !parse_version(APP_VERSION, current))
        return UPDATE_CHECK_FAILED;
    for (int i = 0; i < 3; i++) {
        if (remote[i] > current[i]) return UPDATE_CHECK_AVAILABLE;
        if (remote[i] < current[i]) return UPDATE_CHECK_CURRENT;
    }
    return UPDATE_CHECK_CURRENT;
}
bool update_install(void) {
    Cia c = { 0, 0 };
    if (R_FAILED(amInit())) return false;
    bool ok = false;
    if (R_SUCCEEDED(AM_StartCiaInstall(MEDIATYPE_SD, &c.h))) {
        if (fetch(BASE "StilyTapper.cia", to_cia, &c, 120L))
            ok = R_SUCCEEDED(AM_FinishCiaInstall(c.h));
        else
            AM_CancelCIAInstall(c.h);
    }
    amExit();
    return ok;
}
