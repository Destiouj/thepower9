/* Native Mac OS 9 HTTPS/HTTP client for The Power 9 (Powder Toy v83.0),
 * backed by Aura's Open Transport + mbedTLS (TLS 1.3) AuNet stack.
 * Enables browsing & loading community saves from powdertoy.co.uk /
 * static.powdertoy.co.uk directly on Mac OS 9. */
#include "http.h"
#include "update.h"
#include "SDL/SDL.h"
#include "mac9_net.h"
#include "version.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef MACOS9

typedef struct PwrHttpCtx {
    AuHttpTransfer *xfer;
    AuHttpRequest rq;
    char *url;
    bool has_rq;
    bool started;
    bool done;
    bool keep;
    int status;
    AuNetError net_err;
    int total_len;
    char *body;
    size_t body_len;
    size_t body_cap;
} PwrHttpCtx;

static void upgrade_tpt_url(const char *uri, char *out, size_t cap)
{
    if (!uri || !out || cap == 0)
        return;
    if (strncmp(uri, "http://powdertoy.co.uk", 22) == 0 ||
        strncmp(uri, "http://static.powdertoy.co.uk", 29) == 0) {
        snprintf(out, cap, "https://%s", uri + 7);
    } else {
        snprintf(out, cap, "%s", uri);
    }
}

static void on_response(void *ctx, AuHttpTransfer *t, const AuHttpResponse *r)
{
    (void)t;
    PwrHttpCtx *c = (PwrHttpCtx *)ctx;
    c->status = r->status;
    c->total_len = (r->content_length > 0 && r->content_length <= 32 * 1024 * 1024)
                       ? (int)r->content_length
                       : 0;
}

static void on_data(void *ctx, AuHttpTransfer *t, const void *data, size_t len)
{
    (void)t;
    PwrHttpCtx *c = (PwrHttpCtx *)ctx;
    if (!data || len == 0)
        return;
    if (c->body_len + len > 16u * 1024u * 1024u)
        return;
    if (c->body_len + len + 1 > c->body_cap) {
        size_t ncap = c->body_cap ? c->body_cap * 2 : 4096;
        while (ncap < c->body_len + len + 1)
            ncap *= 2;
        char *nb = (char *)realloc(c->body, ncap);
        if (!nb)
            return;
        c->body = nb;
        c->body_cap = ncap;
    }
    memcpy(c->body + c->body_len, data, len);
    c->body_len += len;
    c->body[c->body_len] = 0;
}

static void on_done(void *ctx, AuHttpTransfer *t, AuNetError err)
{
    (void)t;
    PwrHttpCtx *c = (PwrHttpCtx *)ctx;
    c->xfer = NULL;
    c->net_err = err;
    if (err != AU_NET_OK)
        c->status = 0;
    c->done = true;
}

static void reset_ctx_inner(PwrHttpCtx *c, bool free_body)
{
    if (c->xfer) {
        au_http_cancel(c->xfer);
        c->xfer = NULL;
    }
    if (c->has_rq) {
        au_http_request_free(&c->rq);
        c->has_rq = false;
    }
    if (c->url) {
        free(c->url);
        c->url = NULL;
    }
    if (free_body && c->body) {
        free(c->body);
        c->body = NULL;
    }
    c->body_len = 0;
    c->body_cap = 0;
    c->started = false;
    c->done = false;
    c->status = 0;
    c->net_err = AU_NET_OK;
    c->total_len = 0;
}

static void launch_if_needed(PwrHttpCtx *c)
{
    if (!c || c->started || c->done)
        return;
    c->started = true;
    AuNet *net = mac9_get_net();
    if (!net || !c->has_rq) {
        c->status = 0;
        c->done = true;
        return;
    }
    AuHttpCallbacks cb;
    memset(&cb, 0, sizeof cb);
    cb.ctx = c;
    cb.response = on_response;
    cb.data = on_data;
    cb.done = on_done;
    c->xfer = au_http_start(net, &c->rq, &cb);
    au_http_request_free(&c->rq);
    c->has_rq = false;
    if (!c->xfer) {
        c->status = 0;
        c->done = true;
    }
}

void http_init(char *proxy) { (void)proxy; }
void http_done(void) {}

void *http_async_req_start(void *ctx, char *uri, char *data, int dlen, int keep)
{
    PwrHttpCtx *c = (PwrHttpCtx *)ctx;
    if (!c) {
        c = (PwrHttpCtx *)calloc(1, sizeof *c);
        if (!c)
            return NULL;
    } else {
        reset_ctx_inner(c, true);
    }
    c->keep = (keep != 0);
    if (!uri || !uri[0]) {
        c->done = true;
        return c;
    }

    size_t ucap = strlen(uri) + 16;
    c->url = (char *)malloc(ucap);
    if (!c->url) {
        c->done = true;
        return c;
    }
    upgrade_tpt_url(uri, c->url, ucap);

    au_http_request_init(&c->rq, c->url);
    c->rq.no_cache = true;
    c->rq.total_timeout_ms = 30000;
    au_headers_set(&c->rq.headers, "User-Agent", "PowderToy/83.0 (ThePower9/" PWR9_VERSION "; MacOS9)");
    if (data && dlen > 0) {
        c->rq.method = "POST";
        c->rq.body = au_body_from_bytes(data, (size_t)dlen, "application/x-www-form-urlencoded");
    }
    c->has_rq = true;
    return c;
}

void http_async_add_header(void *ctx, char *name, char *data)
{
    PwrHttpCtx *c = (PwrHttpCtx *)ctx;
    if (!c || !c->has_rq || !name || !data)
        return;
    au_headers_set(&c->rq.headers, name, data);
}

void http_auth_headers(void *ctx, char *user, char *pass, char *session_id)
{
    if (!ctx)
        return;
    if (user && user[0]) {
        if (session_id && session_id[0]) {
            http_async_add_header(ctx, "X-Auth-User-Id", user);
            http_async_add_header(ctx, "X-Auth-Session-Key", session_id);
        } else {
            http_async_add_header(ctx, "X-Auth-User", user);
            if (pass && pass[0])
                http_async_add_header(ctx, "X-Auth-Hash", pass);
        }
    }
}

int http_async_req_status(void *ctx)
{
    PwrHttpCtx *c = (PwrHttpCtx *)ctx;
    if (!c)
        return 1;
    launch_if_needed(c);
    mac9_net_pump();
    return c->done ? 1 : 0;
}

void http_async_get_length(void *ctx, int *total, int *done)
{
    PwrHttpCtx *c = (PwrHttpCtx *)ctx;
    if (!c) {
        if (total) *total = 0;
        if (done) *done = 0;
        return;
    }
    if (total) *total = c->total_len;
    if (done) *done = (int)c->body_len;
}

char *http_async_req_stop(void *ctx, int *ret, int *len)
{
    PwrHttpCtx *c = (PwrHttpCtx *)ctx;
    if (!c) {
        if (ret) *ret = 0;
        if (len) *len = 0;
        return NULL;
    }
    int st = c->status;
    int blen = (int)c->body_len;
    char *body = c->body;
    bool keep = c->keep;
    c->body = NULL;

    /* Release all internal resources now so even a bare free(http) by
     * legacy TPT callers (e.g. interface.c) never leaks. */
    reset_ctx_inner(c, false);

    if (ret) *ret = st;
    if (len) *len = blen;
    if (!keep)
        free(c);
    return body;
}

void http_async_req_close(void *ctx)
{
    PwrHttpCtx *c = (PwrHttpCtx *)ctx;
    if (!c)
        return;
    reset_ctx_inner(c, true);
    free(c);
}

static char *run_sync_req(void *ctx, int *ret, int *len)
{
    if (!ctx) {
        if (ret) *ret = 0;
        if (len) *len = 0;
        return NULL;
    }
    while (!http_async_req_status(ctx))
        SDL_Delay(16);
    return http_async_req_stop(ctx, ret, len);
}

char *http_simple_get(char *uri, int *ret, int *len)
{
    void *ctx = http_async_req_start(NULL, uri, NULL, 0, 0);
    return run_sync_req(ctx, ret, len);
}

char *http_auth_get(char *uri, char *user, char *pass, char *session_id, int *ret, int *len)
{
    void *ctx = http_async_req_start(NULL, uri, NULL, 0, 0);
    if (ctx)
        http_auth_headers(ctx, user, pass, session_id);
    return run_sync_req(ctx, ret, len);
}

char *http_simple_post(char *uri, char *data, int dlen, int *ret, int *len)
{
    void *ctx = http_async_req_start(NULL, uri, data, dlen, 0);
    return run_sync_req(ctx, ret, len);
}

char *http_multipart_post(char *uri, char **names, char **parts, int *plens,
                          char *user, char *pass, char *session_id, int *ret, int *len)
{
    static const char kBound[] = "----ThePower9FormBoundary7MA4YWxkTrZu0gW";
    size_t cap = 1024, used = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) {
        if (ret) *ret = 0;
        if (len) *len = 0;
        return NULL;
    }
    for (int i = 0; names && names[i]; i++) {
        const char *name = names[i];
        const char *val = (parts && parts[i]) ? parts[i] : "";
        size_t vlen = (plens && plens[i] > 0) ? (size_t)plens[i] : strlen(val);
        char hdr[256];
        int hn = snprintf(hdr, sizeof hdr,
                          "--%s\r\nContent-Disposition: form-data; name=\"%s\"\r\n\r\n",
                          kBound, name);
        if (hn < 0)
            continue;
        size_t need = used + (size_t)hn + vlen + 2 + strlen(kBound) + 8;
        if (need > cap) {
            while (cap < need)
                cap *= 2;
            char *nb = (char *)realloc(buf, cap);
            if (!nb) {
                free(buf);
                if (ret) *ret = 0;
                if (len) *len = 0;
                return NULL;
            }
            buf = nb;
        }
        memcpy(buf + used, hdr, (size_t)hn);
        used += (size_t)hn;
        memcpy(buf + used, val, vlen);
        used += vlen;
        buf[used++] = '\r';
        buf[used++] = '\n';
    }
    used += (size_t)snprintf(buf + used, cap - used, "--%s--\r\n", kBound);

    PwrHttpCtx *c = (PwrHttpCtx *)http_async_req_start(NULL, uri, NULL, 0, 0);
    if (!c || !c->has_rq) {
        free(buf);
        return run_sync_req(c, ret, len);
    }
    char ctype[96];
    snprintf(ctype, sizeof ctype, "multipart/form-data; boundary=%s", kBound);
    c->rq.method = "POST";
    c->rq.body = au_body_from_bytes(buf, used, ctype);
    free(buf);
    http_auth_headers(c, user, pass, session_id);
    return run_sync_req(c, ret, len);
}

#else /* Headless host stub for Linux/CI unit tests */

void http_init(char *proxy) { (void)proxy; }
void http_done(void) {}

char *http_simple_get(char *uri, int *ret, int *len)
{
    (void)uri;
    if (ret) *ret = 0;
    if (len) *len = 0;
    return NULL;
}

char *http_auth_get(char *uri, char *user, char *pass, char *session_id, int *ret, int *len)
{
    (void)uri; (void)user; (void)pass; (void)session_id;
    if (ret) *ret = 0;
    if (len) *len = 0;
    return NULL;
}

char *http_simple_post(char *uri, char *data, int dlen, int *ret, int *len)
{
    (void)uri; (void)data; (void)dlen;
    if (ret) *ret = 0;
    if (len) *len = 0;
    return NULL;
}

void http_auth_headers(void *ctx, char *user, char *pass, char *session_id)
{
    (void)ctx; (void)user; (void)pass; (void)session_id;
}

void *http_async_req_start(void *ctx, char *uri, char *data, int dlen, int keep)
{
    (void)ctx; (void)uri; (void)data; (void)dlen; (void)keep;
    return NULL;
}

void http_async_add_header(void *ctx, char *name, char *data)
{
    (void)ctx; (void)name; (void)data;
}

int http_async_req_status(void *ctx) { (void)ctx; return 1; }

void http_async_get_length(void *ctx, int *total, int *done)
{
    (void)ctx;
    if (total) *total = 0;
    if (done) *done = 0;
}

char *http_async_req_stop(void *ctx, int *ret, int *len)
{
    (void)ctx;
    if (ret) *ret = 0;
    if (len) *len = 0;
    return NULL;
}

void http_async_req_close(void *ctx) { (void)ctx; }

char *http_multipart_post(char *uri, char **names, char **parts, int *plens,
                          char *user, char *pass, char *session_id, int *ret, int *len)
{
    (void)uri; (void)names; (void)parts; (void)plens;
    (void)user; (void)pass; (void)session_id;
    if (ret) *ret = 0;
    if (len) *len = 0;
    return NULL;
}

#endif

char *http_ret_text(int ret)
{
    switch (ret) {
    case 0: return "Connection / TLS error";
    case 200: return "OK";
    case 301:
    case 302: return "Moved";
    case 400: return "Bad request";
    case 401: return "Unauthorized";
    case 403: return "Forbidden";
    case 404: return "Not found";
    case 500: return "Server error";
    case 502: return "Bad gateway";
    case 503: return "Service unavailable";
    default: return "HTTP error";
    }
}

/* Native GitHub Releases updater in updater_mac.c handles app updates;
 * keep upstream Powder Toy self-update hooks as no-ops. */
char *exe_name(void) { return "The Power 9"; }
int update_start(char *data, int len) { (void)data; (void)len; return 1; }
int update_finish(void) { return 1; }
void update_cleanup(void) {}
