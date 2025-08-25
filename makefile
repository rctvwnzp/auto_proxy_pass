# List of Nginx versions to compile
NGINX_VERSIONS = \
    1.12.0 \
    1.14.0 \
    1.16.0 \
    1.18.0 \
    1.20.0 \
    1.22.0 \
    1.24.0 \
    1.26.0 \
    1.27.0 \
    1.28.0 \
    1.29.0

NGINX_DIR_BASE = nginxs/nginx
MODULE_DIR = $(PWD)/src
MODULE_NAME = ngx_http_auto_proxy_module

# Default target
all: $(NGINX_VERSIONS:%=module-%)

# Create nginxs directory (if not exists)
nginxs-dir:
	@mkdir -p nginxs

# Download and extract Nginx source (handle each version separately to avoid conflicts)
nginx-src-%: nginxs-dir
	@if [ ! -d $(NGINX_DIR_BASE)-$* ]; then \
		echo "Downloading Nginx $* source..."; \
		cd nginxs && \
		wget -q http://nginx.org/download/nginx-$*.tar.gz && \
		tar -xzf nginx-$*.tar.gz && \
		rm nginx-$*.tar.gz; \
	fi

# Compile dynamic module
module-%: nginx-src-%
	@echo "Compiling Nginx $* module..."
	cd $(NGINX_DIR_BASE)-$* && \
		NGINX_MODULE_VERSION=$* \
		./configure \
		--prefix=/etc/nginx \
		--sbin-path=/usr/sbin/nginx \
		--modules-path=/usr/lib64/nginx/modules \
		--conf-path=/etc/nginx/nginx.conf \
		--pid-path=/var/run/nginx.pid \
		--lock-path=/var/run/nginx.lock \
		--with-http_ssl_module \
		--with-http_realip_module \
		--with-http_addition_module \
		--with-http_sub_module \
		--with-http_dav_module \
		--with-http_flv_module \
		--with-http_mp4_module \
		--with-http_gunzip_module \
		--with-http_gzip_static_module \
		--with-http_random_index_module \
		--with-http_secure_link_module \
		--with-http_stub_status_module \
		--with-http_auth_request_module \
		--with-http_image_filter_module=dynamic \
		--with-threads \
		--with-stream \
		--with-stream_ssl_module \
		--with-stream_ssl_preread_module \
		--with-stream_realip_module \
		--with-http_slice_module \
		--with-compat \
		--add-dynamic-module=$(MODULE_DIR) && \
	make -j$(nproc) modules

# Install module (version-specific)
install-%: module-%
	@echo "Installing Nginx $* module..."
	sudo cp $(NGINX_DIR_BASE)-$*/objs/$(MODULE_NAME).so /usr/lib64/nginx/modules/
	@echo "Module installed! Add the following line in nginx.conf main block:"
	@echo "load_module modules/$(MODULE_NAME).so;"

# Clean build files for a specific version
clean-%:
	@if [ -d $(NGINX_DIR_BASE)-$* ]; then \
		echo "Cleaning Nginx $* build..."; \
		cd $(NGINX_DIR_BASE)-$* && make clean; \
	fi

# Full cleanup
distclean:
	@echo "Performing full cleanup..."
	rm -rf nginxs

# Test a specific version
test-%: module-%
	sudo docker-compose down
	sudo NGINX_VERSION=$* docker-compose up

# Test all versions in parallel
test-all: $(NGINX_VERSIONS:%=test-%)
	@echo "All versions tested."

# Help message
help:
	@echo "Available targets:"
	@echo "  all           - Compile modules (default)"
	@echo "  module-VERS   - Compile a single version module"
	@echo "  install-VERS  - Install a single version module"
	@echo "  clean-VERS    - Clean a single version build"
	@echo "  distclean     - Remove all sources and builds"
	@echo "  test-VERS     - Test a single version"
	@echo "  test-all      - Test all versions"
	@echo "  help          - Show this help message"
	@echo ""
	@echo "Usage:"
	@echo "  make -j all                # Compile all versions in parallel"
	@echo "  make module-1.28.0         # Compile a single version"
	@echo "  make install-1.28.0        # Install a single version"
	@echo "  make test-1.28.0           # Test a single version"

.PHONY: module-% install-% clean-% distclean test-% test-all all
