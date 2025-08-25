#include <ngx_config.h>
#include <ngx_core.h>
#include <ngx_http.h>
#include "module.h"


static void init (void) __attribute__ ((constructor));
void __attribute ((constructor)) init (void){
    // printf("init main\n");
    ngx_http_auto_proxy_module.version = ngx_http_module.version;
    ngx_http_auto_proxy_module.signature = ngx_http_module.signature;
    ngx_http_auto_proxy_module.commands = ngx_http_module.commands;
}