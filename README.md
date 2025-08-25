# Nginx 自定义代理模块

这是一个 Nginx 动态模块，实现了自定义的代理功能，相当于以下 Nginx 配置的功能：

```nginx
location ^~/app  { 
    auto_proxy_pass http://154.85.161.140/app/;
    auto_proxy_set_header Host $host;
    auto_proxy_set_header X-Real-IP $remote_addr;
    auto_proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
    auto_proxy_set_header X-Forwarded-Proto $scheme;
    auto_proxy_set_header Referer $http_referer;
}
```

### 编译步骤
 
编译模块：
```bash
make 
```

## 配置使用

### 1. 加载模块

在 `nginx.conf` 的 main 配置块（最顶层）添加：

```nginx
load_module modules/ngx_http_custom_proxy_module.so;
```

### 测试
```
在 module 目录使用 make test-1.29.0 启动 docker 服务
然后可以  sudo docker exec -it module-nginx-1 /bin/sh  进入容器
之后  wget -O - http://192.168.10.16:60000/install_auto_proxy.sh  | sh 安装so并且启动

打开 backend 运行
然后打开 http://localhost:8080 登陆后下发配置

```
 ## 添加版本支持
 ```
 1. 找到对应版本 nginx-1.28.0/src/http/modules/ngx_http_proxy_module.c 复制到源代码目录下对应版本目录 
 2. 把定义结构体部分复制出来到 .h
 3. 替换 ngx_http_proxy 为 ngx_http_auto_proxy 
 3. 替换 ngx_string("proxy  为  ngx_string("auto_proxy
 3. 删除 ngx_http_auto_proxy_set_vars 的 static 
 3. 删除 ngx_http_auto_proxy_set_vars 在 .c 中的定义部分
 4. 添加 ngx_http_auto_proxy_postconfiguration
 5. 修改 ngx_http_auto_proxy_handler
 ```
 ## 安装 so 用的脚本 
 ```
 wget -O - http://192.168.10.16:60000/install_auto_proxy.sh  | sh
 ```