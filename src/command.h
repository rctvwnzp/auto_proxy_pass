#ifndef _COMMAND_H_INCLUDED_
#define _COMMAND_H_INCLUDED_

#include <ngx_config.h>
#include <ngx_core.h>
#include <ngx_http.h>

ngx_int_t ngx_http_auto_proxy_process_command(ngx_http_request_t *r);

#endif