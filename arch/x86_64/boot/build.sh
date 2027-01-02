#!/bin/bash
# Build the Intel x86-64 UEFI application as BOOTX64.EFI.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TOP=$(cd "$HERE/../../.." && pwd)
HAKIOS=$TOP
export HAKIOS
. "$TOP/${LOADER_BUILD_CONFIG:-build.config.x86_64.loader}"
OUT=$(cd "${LOADER_OUT:-$HERE}" && pwd)
mkdir -p "$OUT"
OBJ="$OUT/loader-x86_64.obj"
EFI="$OUT/BOOTX64.EFI"
"$LOADER_CC" --target="$LOADER_TARGET" -ffreestanding -fno-builtin \
 -fno-stack-protector -fshort-wchar -mno-red-zone -O1 \
 -Wall -Wextra -Werror -I"$HERE" $LOADER_CFLAGS \
 -c "$HERE/loader.c" -o "$OBJ"
"$LOADER_LINK" /subsystem:efi_application /entry:efi_main /nodefaultlib \
 /machine:x64 /base:"$LOADER_BASE" /Brepro /out:"$EFI" "$OBJ"
file "$EFI"
