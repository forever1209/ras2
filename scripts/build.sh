#!/bin/bash
set -e
# 默认构建类型
BUILD_TYPE="Release"
PLATFORM=x86 # 默认是x86平台编译 , 可以选择qnx
conan_args=""
CLEAN=false
WITH_TEST=False
export CONAN_REVISIONS_ENABLED=1

while getopts "p:ctd" opt; do
    case "$opt" in
        p) PLATFORM="$OPTARG" ;;   # 处理 -p 参数，设置 PLATFORM 变量: x86\
        c) CLEAN=true ;;
        t) WITH_TEST=True ;;
        d) BUILD_TYPE=Debug ;;
        ?) echo "Usage: $0 [-p platform -r -t -d] "; exit 1 ;;  # 错误时显示帮助信息
    esac
done
shift $((OPTIND - 1))

cwd=$( cd -- "$( dirname -- "${BASH_SOURCE[0]:-$0}" )" &> /dev/null && pwd )

if [[ "$PLATFORM" == "x86" ]]; then
    echo "build x86"
    conan_args=" -pr:b default -pr:h default -o mach_ras:with_test=${WITH_TEST} -s build_type=${BUILD_TYPE} "
else
    echo "error platform"
fi


function clean()
{
    rm -rf $cwd/build
}
function build()
{
    mkdir -p build
    cd build
    conan install ../conanfile.py --build=missing  $conan_args
    conan build ../conanfile.py

    conan export-pkg ../conanfile.py -f
}

# 执行清理或正常编译
if $CLEAN; then
    clean
fi
build
