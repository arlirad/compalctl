#!/bin/sh
# Cross-build compalctl for Astia against a sysroot assembled from
# astia-packages (libc, gcc/libstdc++, libcurl, mbedtls and yaml-cpp).
set -eu

: "${ASTIA_SYSROOT:?set ASTIA_SYSROOT to the Astia sysroot prefix}"

root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
sysroot=$(CDPATH= cd -- "$ASTIA_SYSROOT" && pwd)
arch=${ASTIA_ARCH:-x86_64}
cxx=${CXX:-clang++}
build=${ASTIA_BUILD_DIR:-$root/build/astia}

case "$arch" in
    x86_64)
        target=${ASTIA_TARGET:-x86_64-unknown-elf}
        processor=x86_64
        arch_flags=-mno-red-zone
        link_flags=
        ;;
    aarch64)
        target=${ASTIA_TARGET:-aarch64-unknown-elf}
        processor=aarch64
        arch_flags="-mno-outline-atomics -mstrict-align"
        link_flags=-fuse-ld=lld
        ;;
    armv7)
        target=${ASTIA_TARGET:-armv7-linux-gnueabihf}
        processor=arm
        arch_flags="-march=armv7-a -marm -mfloat-abi=soft"
        link_flags=-fuse-ld=lld
        ;;
    i686)
        target=${ASTIA_TARGET:-i686-linux-gnu}
        processor=i686
        arch_flags=-mstackrealign
        link_flags=-fuse-ld=lld
        ;;
    riscv64)
        target=${ASTIA_TARGET:-riscv64-unknown-elf}
        processor=riscv64
        arch_flags="-march=rv64gc_zicsr_zifencei_zicntr -mabi=lp64d -mcmodel=medany -msmall-data-limit=0"
        link_flags=-fuse-ld=lld
        ;;
    *)
        echo "compalctl: unknown ASTIA_ARCH '$arch'" >&2
        exit 1
        ;;
esac

resource_dir=$("$cxx" --target="$target" -print-resource-dir 2>/dev/null)
if [ -z "$resource_dir" ] || [ ! -d "$resource_dir" ]; then
    echo "compalctl: clang resource directory not found for $target" >&2
    exit 1
fi

gcc_version=$(find "$sysroot/lib/include/c++" -mindepth 1 -maxdepth 1 -type d -print 2>/dev/null |
    sed 's|.*/||' | sort -V | tail -1)
if [ -z "$gcc_version" ]; then
    echo "compalctl: libstdc++ headers missing under $sysroot" >&2
    exit 1
fi

gcc_include=$sysroot/lib/include/c++/$gcc_version
gcc_target=$target
case "$arch" in
    armv7|i686)
        gcc_target=$(find "$sysroot/lib/gcc" -mindepth 1 -maxdepth 1 -type d -print 2>/dev/null |
            sed 's|.*/||' | head -1)
        ;;
esac
if [ -z "$gcc_target" ] || [ ! -d "$gcc_include/$gcc_target" ]; then
    echo "compalctl: libstdc++ target headers missing under $gcc_include" >&2
    exit 1
fi

gcc_libdir=$sysroot/lib/gcc/$gcc_target/$gcc_version
crt0=$sysroot/lib/crt0.o
crtbegin=$gcc_libdir/crtbegin.o
crtend=$gcc_libdir/crtend.o
libstdcxx=$sysroot/lib/libstdc++.so.6
libgcc_s=$sysroot/lib/libgcc_s.so.1
libc=$sysroot/lib/libc.so
libm=$sysroot/lib/libm.so
libcurl=$sysroot/lib/libcurl.so
yaml_cmake=$sysroot/lib/cmake/yaml-cpp

for path in "$crt0" "$crtbegin" "$crtend" "$libstdcxx" "$libgcc_s" \
    "$libc" "$libm" "$libcurl" "$yaml_cmake/yaml-cpp-config.cmake"; do
    if [ ! -f "$path" ]; then
        echo "compalctl: Astia sysroot input missing: $path" >&2
        exit 1
    fi
done

mkdir -p "$build"

cxx_defines="-D_GLIBCXX11_USE_C99_MATH=1 -D_GLIBCXX98_USE_C99_MATH=1"
cxx_defines="$cxx_defines -D_GLIBCXX_USE_C99_MATH_TR1=0"
cxx_defines="$cxx_defines -D_GLIBCXX11_USE_C99_STDIO=1 -D_GLIBCXX98_USE_C99_STDIO=1"
cxx_defines="$cxx_defines -D_GLIBCXX11_USE_C99_STDLIB=1 -D_GLIBCXX98_USE_C99_STDLIB=1"
cxx_defines="$cxx_defines -D_GLIBCXX11_USE_C99_WCHAR=1 -D_GLIBCXX98_USE_C99_WCHAR=1"

wrapper=$build/astia-cxx
cat >"$wrapper" <<WRAP
#!/bin/bash
args=()
for argument in "\$@"; do
    case "\$argument" in
        -I/usr/include*|-I/usr/local/include*|-isystem/usr/include*|-isystem/usr/local/include*)
            ;;
        -ldl|-lrt|-lpthread)
            ;;
        *)
            args+=("\$argument")
            ;;
    esac
done

common=(--target=$target -D__astia__ -DNO_STDC_ALIGNED_ALLOC -fno-builtin
    -fPIE -fno-stack-protector -fno-asynchronous-unwind-tables $arch_flags
    -nostdinc -nostdinc++
    -isystem "$resource_dir/include"
    -isystem "$gcc_include"
    -isystem "$gcc_include/$gcc_target"
    -isystem "$sysroot/lib/include"
    $cxx_defines)

compile=0
for argument in "\$@"; do
    case "\$argument" in
        -c|-S|-E|-M|-MM) compile=1 ;;
    esac
done

if [ "\$compile" -eq 1 ]; then
    exec "$cxx" "\${common[@]}" "\${args[@]}" -Werror=implicit-function-declaration
fi

exec "$cxx" "\${common[@]}" -nostdlib++ -nostdlib $link_flags \
    -Wl,-Bdynamic -Wl,-pie -Wl,-e,_start \
    -Wl,--dynamic-linker=/lib/ld.astia.so \
    -Wl,-rpath-link,"$sysroot/lib" -Wl,--allow-shlib-undefined \
    "$crt0" "$crtbegin" "\${args[@]}" \
    "$libstdcxx" "$libgcc_s" "$libc" "$libm" "$crtend"
WRAP
chmod +x "$wrapper"

toolchain=$build/astia-toolchain.cmake
cat >"$toolchain" <<CMAKE
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR $processor)
set(CMAKE_CXX_COMPILER "$wrapper")
set(CMAKE_CXX_COMPILER_WORKS 1)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_FIND_ROOT_PATH "$sysroot")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
CMAKE

cmake -S "$root" -B "$build" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$toolchain" \
    -DCMAKE_CXX_COMPILER="$wrapper" \
    -DCMAKE_SKIP_RPATH=ON \
    -DBUILD_TESTING=OFF \
    -DCURL_INCLUDE_DIR="$sysroot/lib/include" \
    -DCURL_LIBRARY="$libcurl" \
    -Dyaml-cpp_DIR="$yaml_cmake"

cmake --build "$build" --parallel "${JOBS:-${NUMBER_OF_PROCESSORS:-2}}"

test -x "$build/compalctl"
echo "compalctl: built $build/compalctl"
