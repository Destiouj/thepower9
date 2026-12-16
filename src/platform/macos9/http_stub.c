/* Offline HTTP & Update stubs for The Power 9 (Mac OS 9). */
#include "http.h"
#include "update.h"

#include <stddef.h>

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

char *http_ret_text(int ret)
{
    (void)ret;
    return "Offline (Mac OS 9 build)";
}

char *exe_name(void) { return "The Power 9"; }
int update_start(char *data, int len) { (void)data; (void)len; return 1; }
int update_finish(void) { return 1; }
void update_cleanup(void) {}
