#!/usr/bin/env bash
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
PS2DEV="${PS2DEV:-$HOME/ps2dev}"
CC="$PS2DEV/ee/bin/mips64r5900el-ps2-elf-gcc"
AR="$PS2DEV/ee/bin/mips64r5900el-ps2-elf-ar"
ROOT="$PS2DEV/webrtc-ps2"
LP="$RUNNER_TEMP/libpeer-ps2-src"
SRC="$ROOT/src"
JOBS="${JOBS:-$(nproc)}"
test -x "$CC"
rm -rf "$LP" "$ROOT"
git clone https://github.com/sepfy/libpeer.git "$LP"
git -C "$LP" checkout 9319aa4
git -C "$LP" submodule update --init --recursive
MBED="$LP/third_party/mbedtls"
UROOT="$LP/third_party/usrsctp"
SROOT="$LP/third_party/libsrtp"
grep -q '"3.4.0"' "$MBED/include/mbedtls/build_info.h"
mkdir -p "$SRC" "$ROOT"/obj/{mbedtls,srtp,usrsctp,peer} "$ROOT/lib" "$ROOT/include/srtp2"
cp -r "$LP" "$SRC/libpeer"
rm -rf "$SRC/libpeer/.git" "$SRC/libpeer/third_party"
cp -r "$UROOT/usrsctplib" "$SRC/usrsctp"
mkdir -p "$SRC/libsrtp"
cp -r "$SROOT/"{include,crypto,srtp} "$SRC/libsrtp/"
(cd "$SRC/libpeer" && patch -p1 --forward < "$HERE/libpeer-gr33n.patch")
python3 "$HERE/patches/patch_libpeer_ps2.py" "$SRC/libpeer/src"
rm -f "$SRC"/libpeer/src/{socket.c,ports.c,mdns.c,peer_signaling.c,ssl_transport.c,CMakeLists.txt}
python3 "$HERE/patches/patch_usrsctp.py" "$SRC/usrsctp"
FLAGS="-O2 -G0 -fno-builtin -ffunction-sections -fdata-sections -D_EE -D_POSIX_THREADS=1 -D_POSIX_READER_WRITER_LOCKS=1 -I$HERE/ps2-shim -I$PS2DEV/ps2sdk/common/include -I$PS2DEV/ps2sdk/ee/include -I$PS2DEV/ps2sdk/ee/network/tcpip/include -I$PS2DEV/ps2sdk/ee/network/netman/include"
# mbedTLS is built once as a superset for HTTPS login + DTLS-SRTP.
MBEDFLAGS=( $FLAGS -I"$HERE" -I"$MBED/include" -I"$MBED/library" '-DMBEDTLS_CONFIG_FILE="xc360_mbedtls_webrtc_config.h"' )
: > "$ROOT/obj/mbedtls.list"
for f in "$MBED"/library/*.c; do echo "$f $ROOT/obj/mbedtls/$(basename "${f%.c}").o" >> "$ROOT/obj/mbedtls.list"; done
while read -r src obj; do "$CC" "${MBEDFLAGS[@]}" -c "$src" -o "$obj"; done < "$ROOT/obj/mbedtls.list"
"$AR" rcs "$ROOT/lib/libmbedtls-xcwebrtc.a" "$ROOT"/obj/mbedtls/*.o
# libsrtp native AES-ICM/HMAC-SHA1 backend (no OpenSSL or extra crypto provider).
SRTP="$SRC/libsrtp"
# PS2SDK newlib defines uint32_t as unsigned long on the EE toolchain.
# Keep every libsrtp translation unit and internal/public prototype ABI-consistent;
# patching only srtp.c and srtp.h leaves cipher callbacks and test locals mismatched.
while IFS= read -r -d '' file; do
  sed -i -e 's/unsigned int /uint32_t /g' "$file"
done < <(find "$SRTP" -type f \( -name '*.c' -o -name '*.h' \) -print0)
# Fail early if any old-width declarations remain in libsrtp.
if grep -R -n --include='*.c' --include='*.h' 'unsigned int' "$SRTP"; then
  echo "libsrtp contains unnormalized unsigned int declarations" >&2
  exit 1
fi
{
 echo '#define PACKAGE_VERSION "2.4.2"'
 echo '#define PACKAGE_STRING "libsrtp2 2.4.2"'
 echo '#define CPU_RISC 1'
 echo '#define HAVE_INTTYPES_H 1'
 echo '#define HAVE_STDINT_H 1'
 echo '#define HAVE_STDLIB_H 1'
 echo '#define HAVE_SYS_TYPES_H 1'
 echo '#define HAVE_UNISTD_H 1'
 echo '#define HAVE_ARPA_INET_H 1'
 echo '#define HAVE_NETINET_IN_H 1'
 echo '#define HAVE_UINT8_T 1'
 echo '#define HAVE_UINT16_T 1'
 echo '#define HAVE_UINT32_T 1'
 echo '#define HAVE_UINT64_T 1'
 echo '#define HAVE_INT32_T 1'
 echo '#define SIZEOF_UNSIGNED_LONG 4'
 echo '#define SIZEOF_UNSIGNED_LONG_LONG 8'
 echo '#define HAVE_INLINE 1'
} > "$SRTP/config.h"
: > "$ROOT/obj/srtp.list"
for f in srtp/srtp.c crypto/cipher/cipher.c crypto/cipher/cipher_test_cases.c crypto/cipher/null_cipher.c crypto/cipher/aes.c crypto/cipher/aes_icm.c crypto/hash/auth.c crypto/hash/auth_test_cases.c crypto/hash/hmac.c crypto/hash/sha1.c crypto/hash/null_auth.c crypto/kernel/alloc.c crypto/kernel/crypto_kernel.c crypto/kernel/err.c crypto/kernel/key.c crypto/math/datatypes.c crypto/replay/rdb.c crypto/replay/rdbx.c; do
 echo "$SRTP/$f $ROOT/obj/srtp/$(basename "${f%.c}").o" >> "$ROOT/obj/srtp.list"
done
while read -r src obj; do "$CC" $FLAGS -DHAVE_CONFIG_H -I"$SRTP" -I"$SRTP/include" -I"$SRTP/crypto/include" -c "$src" -o "$obj"; done < "$ROOT/obj/srtp.list"
"$AR" rcs "$ROOT/lib/libsrtp2-xc.a" "$ROOT"/obj/srtp/*.o
cp "$SRTP/include/srtp.h" "$SRTP/crypto/include/"{auth.h,cipher.h,crypto_types.h} "$ROOT/include/srtp2/"
# usrsctp: AF_CONN only, no background threads.
U="$SRC/usrsctp"
UFLAGS="$FLAGS -D__Userspace__ -DXCW_BAREMETAL -DSCTP_SIMPLE_ALLOCATOR -DSCTP_PROCESS_LEVEL_LOCKS -Wno-address-of-packed-member -Wno-deprecated-declarations -I$U"
: > "$ROOT/obj/usrsctp.list"
for f in netinet/sctp_asconf.c netinet/sctp_auth.c netinet/sctp_bsd_addr.c netinet/sctp_callout.c netinet/sctp_cc_functions.c netinet/sctp_crc32.c netinet/sctp_indata.c netinet/sctp_input.c netinet/sctp_output.c netinet/sctp_pcb.c netinet/sctp_peeloff.c netinet/sctp_sha1.c netinet/sctp_ss_functions.c netinet/sctp_sysctl.c netinet/sctp_timer.c netinet/sctp_userspace.c netinet/sctp_usrreq.c netinet/sctputil.c netinet6/sctp6_usrreq.c user_environment.c user_mbuf.c user_recv_thread.c user_socket.c; do
 echo "$U/$f $ROOT/obj/usrsctp/$(basename "${f%.c}").o" >> "$ROOT/obj/usrsctp.list"
done
while read -r src obj; do "$CC" $UFLAGS -c "$src" -o "$obj"; done < "$ROOT/obj/usrsctp.list"
"$AR" rcs "$ROOT/lib/libusrsctp-xc.a" "$ROOT"/obj/usrsctp/*.o
# libpeer core + PS2 socket/time/UDP port adapters.
P="$SRC/libpeer/src"
PFLAGS=( $FLAGS -DCONFIG_USE_LWIP=0 -DCONFIG_USE_USRSCTP=1 -DLOG_REDIRECT=1 -DLOG_LEVEL=2 -DCONFIG_DTLS_USE_ECDSA=1 -DDISABLE_PEER_SIGNALING=1 '-DMBEDTLS_CONFIG_FILE="xc360_mbedtls_webrtc_config.h"' -I"$P" -I"$U" -I"$ROOT/include" -I"$HERE" -I"$MBED/include" )
: > "$ROOT/obj/peer.list"
for f in address agent base64 dtls_srtp ice peer peer_connection rtcp rtp sctp sdp stun utils; do
 echo "$P/$f.c $ROOT/obj/peer/$f.o" >> "$ROOT/obj/peer.list"
done
echo "$HERE/socket_ps2.c $ROOT/obj/peer/socket_ps2.o" >> "$ROOT/obj/peer.list"
echo "$HERE/ports_ps2.c $ROOT/obj/peer/ports_ps2.o" >> "$ROOT/obj/peer.list"
while read -r src obj; do "$CC" "${PFLAGS[@]}" -c "$src" -o "$obj"; done < "$ROOT/obj/peer.list"
"$AR" rcs "$ROOT/lib/libpeer-xc.a" "$ROOT"/obj/peer/*.o
cp "$P"/*.h "$ROOT/include/"
cp "$U/usrsctp.h" "$ROOT/include/"
cp "$HERE/xcw_port.h" "$ROOT/include/"
cp "$HERE/xc360_mbedtls_webrtc_config.h" "$HERE/timing_alt.h" "$ROOT/include/"
cp -r "$MBED/include/mbedtls" "$MBED/include/psa" "$ROOT/include/"
echo "PS2 WebRTC libraries built in $ROOT"
ls -lh "$ROOT"/lib/*.a
