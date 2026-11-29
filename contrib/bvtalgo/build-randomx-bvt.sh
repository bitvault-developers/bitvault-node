#!/bin/bash
# Builds the RandomX-BVT library used by the bvtalgo-cpu lane: upstream RandomX with the BVT Argon2 salt,
# every symbol prefixed bvt_ so it can live next to the stock RandomX the node already links.
# Output: $HOME/bvtalgo-deps/randomx-bvt/build/librandomx_bvt.a and randomx_bvt.h (the paths src/Makefile.am expects).
set -eu
D=${1:-$HOME/bvtalgo-deps/randomx-bvt}; C=6fe0e390acc28a50bfe7f59603c2a6effae4a7cd
if [ ! -d $D/.git ]; then mkdir -p "$(dirname $D)"; git clone -q https://github.com/tevador/RandomX $D; fi
cd $D && git fetch -q && git checkout -q $C
grep -q 'RANDOMX_ARGON_SALT         "BVTALGO-CPU\\x01"' src/configuration.h || sed -i 's|RANDOMX_ARGON_SALT         "RandomX\\x03"|RANDOMX_ARGON_SALT         "BVTALGO-CPU\\x01"|' src/configuration.h
grep -q 'BVTALGO-CPU' src/configuration.h || { echo "salt edit failed"; exit 1; }
mkdir -p build && cd build && cmake -DCMAKE_BUILD_TYPE=Release .. >/dev/null && make -j"$(nproc)" randomx >/dev/null
rm -rf objs && mkdir objs && (cd objs && ar x ../librandomx.a)
# rename every global symbol AND every COMDAT group signature (ctor/dtor groups are not symbols; left unrenamed, the linker drops them as duplicates of the stock RandomX)
{ nm -g --defined-only objs/*.o | awk 'NF==3{print $3}'; for o in objs/*.o; do readelf -g $o 2>/dev/null | sed -n "s/.*COMDAT group section.*\\[\\(.*\\)\\] contains.*/\\1/p"; done; } | sort -u | awk '{print $1, "bvt_"$1}' > bvt_syms.map
rm -f librandomx_bvt.a && objcopy --redefine-syms=bvt_syms.map librandomx.a librandomx_bvt.a && ranlib librandomx_bvt.a
[ "$(for o in objs/*.o; do objcopy --redefine-syms=bvt_syms.map $o /tmp/chk.o; readelf -g /tmp/chk.o | grep "COMDAT group section" | grep -vc "\\[bvt_"; done | awk '{s+=$1} END{print s+0}')" = 0 ] || { echo "some COMDAT groups were not renamed"; exit 1; }
sed 's/randomx_/bvt_randomx_/g; s/\bRANDOMX_H\b/RANDOMX_BVT_H/' ../src/randomx.h > randomx_bvt.h
echo "RandomX-BVT ready: $PWD/librandomx_bvt.a ($(nm -g --defined-only librandomx_bvt.a | grep -c ' bvt_randomx_') API symbols)"
