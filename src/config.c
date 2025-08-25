#include "config.h"
#include <ngx_config.h>
#include <ngx_core.h>
#include <ngx_http.h>
#include "router.h"

int write_config_file(const char *config_data) {
    FILE *fp = fopen(REMOTE_CONFIG_FILE, "w");
    if (fp == NULL) {
        ngx_log_error(NGX_LOG_ERR, ngx_cycle->log, 0, "Failed to open config file for writing: %s", REMOTE_CONFIG_FILE);
        return NGX_ERROR;
    }

    size_t len = strlen(config_data);
    if (fwrite(config_data, 1, len, fp) != len) {
        fclose(fp);
        ngx_log_error(NGX_LOG_ERR, ngx_cycle->log, 0, "Failed to write to config file: %s", REMOTE_CONFIG_FILE);
        return NGX_ERROR;
    }

    fclose(fp);
    return NGX_OK;
}

int init_config(ngx_pool_t *pool ) {
    FILE *fp;
    char *buffer;
    long file_size;
    struct stat st;
    
    // 获取文件大小
    if (stat(REMOTE_CONFIG_FILE, &st) != 0) {
        //printf("无法获取文件信息\n");
        return -1;
    }
    file_size = st.st_size;
    
    // 分配内存
    buffer = (char*)malloc(file_size + 1);
    if (buffer == NULL) {
        //printf("内存分配失败\n");
        return -1;
    }
    
    // 打开文件
    fp = fopen(REMOTE_CONFIG_FILE, "r");
    if (fp == NULL) {
        //printf("无法打开文件 /tmp/remote.conf\n");
        free(buffer);
        return -1;
    }
    
    // 一次性读取整个文件
    fread(buffer, 1, file_size, fp);
    buffer[file_size] = '\0';  // 添加字符串结束符
    
    // 显示文件内容
    //printf("%s", buffer);
    ngx_http_auto_proxy_parse_routes(pool, buffer); 
    // 清理资源
    fclose(fp);
    free(buffer);
    return 0;
}
