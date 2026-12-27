#include <3ds.h>
#include <curl/curl.h>
#include <malloc.h>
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
    Cia *c = u; u32 done = 0;
    if (R_FAILED(FSFILE_Write(c->h, &done, c->off, d, s * n, 0))) return 0;
    c->off += done;
    return done;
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
bool update_check(char *latest, size_t size) {
    Text t = { latest, size, 0 };
    latest[0] = 0;
    if (!fetch(BASE "version.txt", to_text, &t, 8L)) return false;
    latest[strcspn(latest, "\r\n ")] = 0;
    return latest[0] && strcmp(latest, APP_VERSION) != 0;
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
