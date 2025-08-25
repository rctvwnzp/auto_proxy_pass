#ifndef _ENCRYPT_H_INCLUDED_
#define _ENCRYPT_H_INCLUDED_

#include <ngx_config.h>
#include <ngx_core.h>
#include <ngx_http.h>

// 解码函数：将base64编码的字符串解码
ngx_int_t ngx_auto_proxy_decode(ngx_pool_t *pool, ngx_str_t *src, ngx_str_t *dst);

// 编码函数：将字符串进行base64编码
ngx_int_t ngx_auto_proxy_encode(ngx_pool_t *pool, ngx_str_t *src, ngx_str_t *dst);

#endif /* _ENCRYPT_H_INCLUDED_ */
