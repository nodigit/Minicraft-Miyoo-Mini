#!/bin/sh
set -eu
cd "$(dirname "$0")"
CC=${CC:-clang}
T='--target=arm-linux-gnueabihf -mcpu=cortex-a7 -marm -mfloat-abi=hard'
mkdir -p build
{ echo '.syntax unified'; echo '.text'; for sym in __libc_start_main time open read write close rename unlink ioctl __aeabi_memcpy __aeabi_memclr memset memcpy; do printf '.global %s\n.type %s,%%function\n%s: bx lr\n' "$sym" "$sym" "$sym"; done; } > build/stub.S
$CC $T -fuse-ld=lld -nostdlib -shared -Wl,-soname,libc.so.6 build/stub.S -o build/libc.so.6
$CC $T -O2 -ffreestanding -fno-builtin -fno-stack-protector -fno-pie -Wall -Wextra -c game.c -o build/game.o
$CC $T -fuse-ld=lld -nostdlib -no-pie -Wl,--dynamic-linker,/lib/ld-linux-armhf.so.3 -Wl,--allow-shlib-undefined -Wl,-z,now -Wl,--no-undefined start.S build/game.o ../../Roms/PORTS/Games/MinicraftMiyooMini/lib/libSDL-1.2.so.0 build/libc.so.6 -o build/minicraft
