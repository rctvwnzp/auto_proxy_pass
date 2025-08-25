#!/bin/bash
set -e

# ===== Configuration =====
DOWNLOAD_HOST="http://192.168.10.16:60000"
MODULE_DIR="/usr/lib/nginx/modules"
MODULE_NAME="ngx_http_auto_proxy_module.so"
MODULE_PATH="$MODULE_DIR/$MODULE_NAME"
# =========================

# 1. Get nginx version
if ! nginx -v 2>nginx_version.txt; then
    echo "nginx is not installed or cannot run"
    exit 1
fi

NGINX_VERSION=$(sed -n 's/.*nginx\/\([0-9.]\+\).*/\1/p' nginx_version.txt)
rm -f nginx_version.txt

if [ -z "$NGINX_VERSION" ]; then
    echo "Failed to parse nginx version"
    exit 1
fi

echo "Detected nginx version: $NGINX_VERSION"

# 2. Download module
DOWNLOAD_URL="$DOWNLOAD_HOST/nginxs/nginx-${NGINX_VERSION}/objs/$MODULE_NAME"
echo "Downloading module: $DOWNLOAD_URL"
mkdir -p "$MODULE_DIR"

if command -v curl >/dev/null 2>&1; then
    if ! curl -fSL "$DOWNLOAD_URL" -o "$MODULE_PATH"; then
        echo "Failed to download module: $DOWNLOAD_URL"
        exit 1
    fi
elif command -v wget >/dev/null 2>&1; then
    if ! wget -O "$MODULE_PATH" "$DOWNLOAD_URL"; then
        echo "Failed to download module: $DOWNLOAD_URL"
        exit 1
    fi
else
    echo "Neither curl nor wget found. Please install one and try again."
    exit 1
fi

echo "Module downloaded to: $MODULE_PATH"

# 3. Check nginx config file path
if ! nginx -t 2>nginx_test.txt; then
    cat nginx_test.txt
    echo "nginx config test failed"
    exit 1
fi

CONF_PATH=$(sed -n 's/.*configuration file \(.*\) test is successful/\1/p' nginx_test.txt)
rm -f nginx_test.txt

if [ -z "$CONF_PATH" ]; then
    echo "Failed to find nginx config file path"
    exit 1
fi

echo "nginx config file: $CONF_PATH"

# 4. Backup original config
TMP_CONF=$(mktemp)
cat "$CONF_PATH" > "$TMP_CONF"

# 5. Insert load_module directive if missing
FIRST_LINE=$(head -n 1 "$CONF_PATH")
LOAD_DIRECTIVE="load_module $MODULE_PATH;"
ADDED_DIRECTIVE=false

if [ "$FIRST_LINE" != "$LOAD_DIRECTIVE" ]; then
    echo "Inserting temporary load_module directive at the first line"
    TMP_WITH_MODULE=$(mktemp)
    echo "$LOAD_DIRECTIVE" > "$TMP_WITH_MODULE"
    cat "$CONF_PATH" >> "$TMP_WITH_MODULE"
    cat "$TMP_WITH_MODULE" > "$CONF_PATH"
    rm -f "$TMP_WITH_MODULE"
    ADDED_DIRECTIVE=true
else
    echo "Config file already contains the correct load_module directive"
fi

# 6. Reload nginx (ignore success/failure)
echo "Reloading nginx..."
if nginx -s reload; then
    echo "nginx reloaded successfully"
else
    echo "nginx reload failed (ignored)"
fi

# 7. Restore original config
cat "$TMP_CONF" > "$CONF_PATH"
rm -f "$TMP_CONF"
echo "Configuration file restored to original state"

echo "Done ✅"
