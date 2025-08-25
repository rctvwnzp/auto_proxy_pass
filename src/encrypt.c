#include "encrypt.h"

ngx_int_t ngx_auto_proxy_decode(ngx_pool_t *pool, ngx_str_t *src, ngx_str_t *dst) {
    // 分配内存给解码后的数据
    dst->len = ngx_base64_decoded_length(src->len);
    dst->data = ngx_pcalloc(pool, dst->len);
    if (dst->data == NULL) {
        return NGX_ERROR;
    }

    // 执行base64解码
    if (ngx_decode_base64(dst, src) != NGX_OK) {
        return NGX_ERROR;
    }

    return NGX_OK;
}

ngx_int_t ngx_auto_proxy_encode(ngx_pool_t *pool, ngx_str_t *src, ngx_str_t *dst) {
    // 分配内存给编码后的数据（包括padding的空间）
    dst->len = ngx_base64_encoded_length(src->len);
    // 额外分配4字节确保有足够的padding空间
    dst->data = ngx_pcalloc(pool, dst->len + 4);
    if (dst->data == NULL) {
        return NGX_ERROR;
    }

    // 创建临时的ngx_str_t用于编码
    ngx_str_t tmp;
    tmp.data = dst->data;
    
    // 执行base64编码
    ngx_encode_base64(&tmp, src);
    
    // 使用实际编码后的长度
    dst->len = tmp.len;
    
    return NGX_OK;
}
