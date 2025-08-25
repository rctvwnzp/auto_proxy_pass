// router.h

#ifndef NGX_HTTP_PROXY_MODULE_ROUTER_H_1_22_0
#define NGX_HTTP_PROXY_MODULE_ROUTER_H_1_22_0

#include "module.h"
#include <ngx_config.h>
#include <ngx_core.h>
#include <ngx_http.h>

// 使用链表结构的路由表定义
typedef struct ngx_http_auto_proxy_route_s ngx_http_auto_proxy_route_t;

struct ngx_http_auto_proxy_route_s {
    ngx_str_t uri_prefix;     // URI前缀
    ngx_str_t upstream_url;   // 对应的后端URL
    ngx_http_auto_proxy_route_t *next;
};

// 全局链表头
extern ngx_http_auto_proxy_route_t *ngx_http_auto_proxy_routes_head;

// 函数声明

// 查找匹配的路由
ngx_http_auto_proxy_route_t* ngx_http_auto_proxy_find_route(ngx_str_t *uri);

// 添加单个路由
ngx_int_t ngx_http_auto_proxy_add_route(ngx_pool_t *pool, ngx_str_t *uri_prefix, ngx_str_t *upstream_url);

// 解析多行路由字符串并批量添加
void ngx_http_auto_proxy_parse_routes(ngx_pool_t *pool, const char *routes_str);

// 解析upstream URL并设置resolved结构
ngx_int_t ngx_http_auto_proxy_setup_upstream(ngx_http_request_t *r, ngx_http_auto_proxy_loc_conf_t *plcf, ngx_str_t *upstream_url);

// 辅助函数：解析主机和端口
ngx_int_t ngx_http_auto_proxy_parse_host_port(ngx_str_t *host_port_str, 
                                            ngx_str_t *host, 
                                            ngx_uint_t *port);

// 辅助函数：解析协议并去除协议前缀
ngx_int_t ngx_http_auto_proxy_parse_protocol(ngx_str_t *upstream_url,
                                           ngx_str_t *schema,
                                           ngx_str_t *host_port);

// 判断是否为IP地址
ngx_int_t ngx_http_auto_proxy_is_ip_address(ngx_str_t *host);

#endif // NGX_HTTP_PROXY_MODULE_ROUTER_H