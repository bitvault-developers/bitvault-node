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
rm -rf one && mkdir one && (cd one && ar x ../librandomx.a && ld -r -o randomx_all.o *.o)   # one object: every internal reference is bound here
nm -g --defined-only one/randomx_all.o | awk 'NF==3{print $3}' | sort -u | awk '{print $1, "bvt_"$1}' > bvt_syms.map
objcopy --redefine-syms=bvt_syms.map one/randomx_all.o one/randomx_all_bvt.o && rm -f librandomx_bvt.a && ar rcs librandomx_bvt.a one/randomx_all_bvt.o
sed 's/randomx_/bvt_randomx_/g; s/\bRANDOMX_H\b/RANDOMX_BVT_H/' ../src/randomx.h > randomx_bvt.h
echo "RandomX-BVT ready: $PWD/librandomx_bvt.a ($(nm -g --defined-only librandomx_bvt.a | grep -c ' bvt_randomx_') API symbols)"
