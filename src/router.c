// router.c

#include "router.h"
#include <ngx_config.h>
#include <ngx_core.h>
#include <ngx_http.h>
#include "module.h"

// 全局链表头
ngx_http_auto_proxy_route_t *ngx_http_auto_proxy_routes_head = NULL;

// 查找匹配的路由 - 使用最长匹配优先
ngx_http_auto_proxy_route_t*
ngx_http_auto_proxy_find_route(ngx_str_t *uri)
{
    ngx_http_auto_proxy_route_t *route;
    ngx_http_auto_proxy_route_t *best_match = NULL;
    size_t best_match_len = 0;

    ngx_log_debug1(NGX_LOG_DEBUG_HTTP, ngx_cycle->log, 0,
                   "auto proxy finding route for URI: \"%V\"", uri);

    for (route = ngx_http_auto_proxy_routes_head; route != NULL; route = route->next) {
        ngx_log_debug2(NGX_LOG_DEBUG_HTTP, ngx_cycle->log, 0,
                       "auto proxy checking route: \"%V\" -> \"%V\"",
                       &route->uri_prefix, &route->upstream_url);

        if (uri->len >= route->uri_prefix.len &&
            ngx_strncmp(uri->data, route->uri_prefix.data, route->uri_prefix.len) == 0) {

            if (uri->len == route->uri_prefix.len ||
                uri->data[route->uri_prefix.len] == '/' ||
                route->uri_prefix.data[route->uri_prefix.len - 1] == '/') {

                if (route->uri_prefix.len > best_match_len) {
                    best_match = route;
                    best_match_len = route->uri_prefix.len;

                    ngx_log_debug2(NGX_LOG_DEBUG_HTTP, ngx_cycle->log, 0,
                                   "auto proxy new best match: \"%V\" -> \"%V\"",
                                   &route->uri_prefix, &route->upstream_url);
                }
            }
        }
    }

    if (best_match) {
        ngx_log_debug2(NGX_LOG_DEBUG_HTTP, ngx_cycle->log, 0,
                       "auto proxy final route selected: \"%V\" -> \"%V\"",
                       &best_match->uri_prefix, &best_match->upstream_url);
    } else {
        ngx_log_debug1(NGX_LOG_DEBUG_HTTP, ngx_cycle->log, 0,
                       "auto proxy no route found for URI: \"%V\"", uri);
    }

    return best_match;
}

// 添加路由项
ngx_int_t
ngx_http_auto_proxy_add_route(ngx_pool_t *pool, ngx_str_t *uri_prefix, ngx_str_t *upstream_url)
{
    ngx_http_auto_proxy_route_t *new_route;

    new_route = ngx_pcalloc(pool, sizeof(ngx_http_auto_proxy_route_t));
    if (new_route == NULL) {
        return NGX_ERROR;
    }

    new_route->uri_prefix.data = ngx_pnalloc(pool, uri_prefix->len);
    new_route->upstream_url.data = ngx_pnalloc(pool, upstream_url->len);
    if (new_route->uri_prefix.data == NULL || new_route->upstream_url.data == NULL) {
        return NGX_ERROR;
    }

    ngx_memcpy(new_route->uri_prefix.data, uri_prefix->data, uri_prefix->len);
    ngx_memcpy(new_route->upstream_url.data, upstream_url->data, upstream_url->len);
    new_route->uri_prefix.len = uri_prefix->len;
    new_route->upstream_url.len = upstream_url->len;

    // 插入到链表头部
    new_route->next = ngx_http_auto_proxy_routes_head;
    ngx_http_auto_proxy_routes_head = new_route;

    ngx_log_error(NGX_LOG_NOTICE, ngx_cycle->log, 0,
                  "auto proxy added route: \"%V\" -> \"%V\"",
                  &new_route->uri_prefix, &new_route->upstream_url);

    return NGX_OK;
}

// 解析多行路由字符串并添加
void ngx_http_auto_proxy_parse_routes(ngx_pool_t *pool, const char *routes_str)
{
    if (routes_str == NULL) return;

    size_t len = strlen(routes_str);
    char *routes_copy = ngx_palloc(pool, len + 1);
    if (routes_copy == NULL) return;

    strcpy(routes_copy, routes_str);

    char *line = strtok(routes_copy, "\n");
    while (line != NULL) {
        // 去除行尾回车符
        size_t line_len = strlen(line);
        if (line_len > 0 && line[line_len - 1] == '\r') {
            line[line_len - 1] = '\0';
        }

        // 去除行首空格
        while (*line == ' ' || *line == '\t') line++;
        
        if (*line == '\0' || *line == '#') {
            line = strtok(NULL, "\n");
            continue;
        }

        // 查找第一个空格作为分隔符
        char *space = NULL;
        char *p = line;
        while (*p != '\0') {
            if (*p == ' ' || *p == '\t') {
                space = p;
                break;
            }
            p++;
        }

        if (space != NULL) {
            *space = '\0';
            char *prefix = line;
            char *url = space + 1;

            // 跳过URL前的空格
            while (*url == ' ' || *url == '\t') url++;

            if (*prefix != '\0' && *url != '\0') {
                ngx_str_t prefix_str = {(size_t)strlen(prefix), (u_char *)prefix};
                ngx_str_t url_str = {(size_t)strlen(url), (u_char *)url};

                ngx_http_auto_proxy_add_route(pool, &prefix_str, &url_str);
            }
        } else {
            ngx_log_error(NGX_LOG_WARN, ngx_cycle->log, 0,
                          "auto proxy invalid route format: \"%s\"", line);
        }

        line = strtok(NULL, "\n");
    }
}
 
 
// 辅助函数：解析协议并去除协议前缀
ngx_int_t
ngx_http_auto_proxy_parse_protocol(ngx_str_t *upstream_url,
                                   ngx_str_t *schema,
                                   ngx_str_t *host_port)
{
    u_char *start = upstream_url->data;
    u_char *end = upstream_url->data + upstream_url->len;
    u_char *p;
    
    // 查找 "://" 分隔符
    for (p = start; p < end - 2; p++) {
        if (p[0] == ':' && p[1] == '/' && p[2] == '/') {
            // 找到协议分隔符
            schema->data = start;
            schema->len = p - start + 3;  // 包含 "://"
            
            // 设置主机端口部分（去除协议前缀）
            host_port->data = p + 3;
            host_port->len = end - (p + 3);
            
            return NGX_OK;
        }
    }
    
    // 没有找到协议，默认为http://
    ngx_str_set(schema, "http://");
    host_port->data = start;
    host_port->len = upstream_url->len;
    
    return NGX_OK;
}

// 辅助函数：解析主机和端口（从不包含协议的字符串中解析）
ngx_int_t
ngx_http_auto_proxy_parse_host_port(ngx_str_t *host_port_str, 
                                    ngx_str_t *host, 
                                    ngx_uint_t *port)
{
    u_char *p, *start, *end;
    ngx_str_t port_str;
    
    start = host_port_str->data;
    end = host_port_str->data + host_port_str->len;
    
    // 查找冒号位置
    p = ngx_strlchr(start, end, ':');
    
    if (p == NULL) {
        // 没有端口，使用默认端口80
        host->data = start;
        host->len = host_port_str->len;
        *port = 80;
        return NGX_OK;
    }
    
    // 设置主机部分
    host->data = start;
    host->len = p - start;
    
    // 解析端口部分
    port_str.data = p + 1;
    port_str.len = end - (p + 1);
    
    *port = ngx_atoi(port_str.data, port_str.len);
    if (*port == (ngx_uint_t)NGX_ERROR || *port == 0 || *port > 65535) {
        return NGX_ERROR;
    }
    
    return NGX_OK;
}

// 判断是否为IP地址
ngx_int_t ngx_http_auto_proxy_is_ip_address(ngx_str_t *host)
{
    u_char *p, *end;
    ngx_int_t dot_count = 0;
    
    p = host->data;
    end = host->data + host->len;
    
    while (p < end) {
        if (*p == '.') {
            dot_count++;
            if (dot_count > 3) {
                return 0;  // 不是有效的IPv4地址
            }
        } else if (*p < '0' || *p > '9') {
            return 0;  // 包含非数字字符，不是IP地址
        }
        p++;
    }
    
    return (dot_count == 3) ? 1 : 0;  // IPv4地址应该有3个点
}
 
// 解析upstream URL并设置resolved结构
ngx_int_t
ngx_http_auto_proxy_setup_upstream(ngx_http_request_t *r, 
                                   ngx_http_auto_proxy_loc_conf_t *plcf,
                                   ngx_str_t *upstream_url)
{
    ngx_url_t  u_url;
    ngx_http_upstream_t *u;
    ngx_http_upstream_resolved_t *ur;
    ngx_str_t host, schema, host_port;
    ngx_uint_t port;
    ngx_uint_t default_port;
    
    // 解析协议和主机端口部分
    if (ngx_http_auto_proxy_parse_protocol(upstream_url, &schema, &host_port) != NGX_OK) {
        ngx_log_error(NGX_LOG_ERR, r->connection->log, 0,
                      "invalid upstream URL format: \"%V\"", upstream_url);
        return NGX_HTTP_BAD_REQUEST;
    }
    
    // 解析主机和端口
    if (ngx_http_auto_proxy_parse_host_port(&host_port, &host, &port) != NGX_OK) {
        ngx_log_error(NGX_LOG_ERR, r->connection->log, 0,
                      "invalid host:port format in upstream URL: \"%V\"", &host_port);
        return NGX_HTTP_BAD_REQUEST;
    }
    
    // 根据协议确定默认端口
    if (ngx_strncmp(schema.data, "https://", 8) == 0) {
        default_port = 443;
        if (port == 80) {  // 如果没有指定端口，使用https默认端口
            port = 443;
        }
    } else {
        default_port = 80;
    }
    
    // 准备URL结构
    ngx_memzero(&u_url, sizeof(ngx_url_t));
    
    // 设置URL为不包含协议的主机端口部分
    u_url.url = host_port;
    u_url.uri_part = 1;
    u_url.default_port = default_port;
    
    // 根据主机类型决定是否需要解析
    // 如果是IP地址，则不需要DNS解析
    u_url.no_resolve = ngx_http_auto_proxy_is_ip_address(&host);
    
    ngx_log_debug4(NGX_LOG_DEBUG_HTTP, r->connection->log, 0,
                   "auto proxy upstream: schema=\"%V\", host=\"%V\", port=%ui, no_resolve=%i",
                   &schema, &host, port, u_url.no_resolve);
    
    // 添加详细的URL解析日志
    ngx_log_error(NGX_LOG_NOTICE, r->connection->log, 0,
                  "auto proxy setup_upstream: original_url=\"%V\", schema=\"%V\", host_port=\"%V\", host=\"%V\", port=%ui",
                  upstream_url, &schema, &host_port, &host, port);
    
    // 创建upstream
    if (ngx_http_upstream_create(r) != NGX_OK) {
        return NGX_HTTP_INTERNAL_SERVER_ERROR;
    }
    
    u = r->upstream;
    
    // 分配resolved结构
    ur = ngx_pcalloc(r->pool, sizeof(ngx_http_upstream_resolved_t));
    if (ur == NULL) {
        return NGX_HTTP_INTERNAL_SERVER_ERROR;
    }
    
    u->resolved = ur;
    
    // 解析URL
    if (ngx_parse_url(r->pool, &u_url) != NGX_OK) {
        if (u_url.err) {
            ngx_log_error(NGX_LOG_ERR, r->connection->log, 0,
                          "%s in upstream \"%V\"", u_url.err, &u_url.url);
        }
        return NGX_HTTP_BAD_REQUEST;
    }
    
    // 添加URL解析后的日志
    ngx_log_error(NGX_LOG_NOTICE, r->connection->log, 0,
                  "auto proxy after ngx_parse_url: naddrs=%ui, port=%ui, default_port=%ui",
                  u_url.naddrs, u_url.port, u_url.default_port);
    
    if (u_url.addrs && u_url.naddrs > 0) {
        struct sockaddr_in *sin = (struct sockaddr_in *)u_url.addrs[0].sockaddr;
        ngx_log_error(NGX_LOG_NOTICE, r->connection->log, 0,
                      "auto proxy parsed address: %s:%d",
                      inet_ntoa(sin->sin_addr), ntohs(sin->sin_port));
    }
    
    // 设置resolved信息
    if (u_url.addrs && u_url.naddrs > 0) {
        ur->sockaddr = u_url.addrs[0].sockaddr;
        ur->socklen = u_url.addrs[0].socklen;
        ur->naddrs = u_url.naddrs;
        ur->host = u_url.addrs[0].name;
    } else {
        // 如果没有解析到地址，设置主机名用于后续解析
        ur->host.data = ngx_pnalloc(r->pool, host.len);
        if (ur->host.data == NULL) {
            return NGX_HTTP_INTERNAL_SERVER_ERROR;
        }
        ngx_memcpy(ur->host.data, host.data, host.len);
        ur->host.len = host.len;
        ur->naddrs = 0;
    }
    
    ur->port = port;
    ur->no_port = (port == default_port) ? 1 : 0;
    
    // 添加resolved结构设置后的日志
    ngx_log_error(NGX_LOG_NOTICE, r->connection->log, 0,
                  "auto proxy resolved set: host=\"%V\", port=%ui, no_port=%i, naddrs=%ui",
                  &ur->host, ur->port, ur->no_port, ur->naddrs);
    
    if (ur->sockaddr) {
        struct sockaddr_in *sin = (struct sockaddr_in *)ur->sockaddr;
        ngx_log_error(NGX_LOG_NOTICE, r->connection->log, 0,
                      "auto proxy resolved sockaddr: %s:%d",
                      inet_ntoa(sin->sin_addr), ntohs(sin->sin_port));
    }
    
    // 设置schema和vars - 使用从upstream_url解析出的协议
    plcf->vars.schema.data = ngx_pnalloc(r->pool, schema.len);
    if (plcf->vars.schema.data == NULL) {
        return NGX_HTTP_INTERNAL_SERVER_ERROR;
    }
    ngx_memcpy(plcf->vars.schema.data, schema.data, schema.len);
    plcf->vars.schema.len = schema.len;
    
    plcf->vars.key_start = plcf->vars.schema;
    plcf->url = *upstream_url;  // 保存完整的原始URL
    
    ngx_http_auto_proxy_set_vars(&u_url, &plcf->vars);
    
    ngx_log_debug5(NGX_LOG_DEBUG_HTTP, r->connection->log, 0,
                   "auto proxy upstream resolved: schema=\"%V\", host=\"%V\", "
                   "port=%ui, naddrs=%ui, no_port=%i",
                   &schema, &ur->host, ur->port, ur->naddrs, ur->no_port);
    
    return NGX_OK;
}


