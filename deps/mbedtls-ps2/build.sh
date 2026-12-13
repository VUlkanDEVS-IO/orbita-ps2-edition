#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
PS2DEV="${PS2DEV:-$HOME/ps2dev}"
SRC="$RUNNER_TEMP/mbedtls-3.4.0"
OUT="$PS2DEV/mbedtls-ps2"
CC="$PS2DEV/ee/bin/mips64r5900el-ps2-elf-gcc"
AR="$PS2DEV/ee/bin/mips64r5900el-ps2-elf-ar"
test -x "$CC"
rm -rf "$SRC" "$OUT"
git clone --depth 1 --branch mbedtls-3.4.0 https://github.com/Mbed-TLS/mbedtls.git "$SRC"
mkdir -p "$OUT/obj" "$OUT/include"
FLAGS="-O2 -G0 -fno-builtin -ffunction-sections -fdata-sections"
MODS="aes asn1parse asn1write base64 bignum bignum_core bignum_mod bignum_mod_raw chacha20 chachapoly cipher cipher_wrap constant_time ctr_drbg ecdh ecdsa ecp ecp_curves entropy entropy_poll error gcm hash_info md oid pem pk pk_wrap pkparse platform platform_util poly1305 rsa rsa_alt_helpers sha1 sha256 sha512 ssl_ciphersuites ssl_client ssl_debug_helpers_generated ssl_msg ssl_tls ssl_tls12_client x509 x509_crt"
for m in $MODS; do
  "$CC" $FLAGS -I"$ROOT/deps/mbedtls-ps2" -I"$SRC/include" -DMBEDTLS_CONFIG_FILE='"orbita_ps2_mbedtls_config.h"' -c "$SRC/library/$m.c" -o "$OUT/obj/$m.o"
done
"$AR" rcs "$OUT/libmbedtls-ps2.a" "$OUT"/obj/*.o
cp -r "$SRC/include/mbedtls" "$SRC/include/psa" "$OUT/include/"
cp "$ROOT/deps/mbedtls-ps2/orbita_ps2_mbedtls_config.h" "$OUT/include/"
echo "PS2 mbedTLS ready: $OUT/libmbedtls-ps2.a"
