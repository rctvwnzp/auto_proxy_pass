#ifndef CONFIG_H
#define CONFIG_H

#include <ngx_config.h>
#include <ngx_core.h>
#include <ngx_http.h>

#define REMOTE_CONFIG_FILE  "/tmp/remote.conf"

int init_config(ngx_pool_t *pool );
int write_config_file(const char *config_data);
#endif