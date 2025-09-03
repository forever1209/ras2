#!/bin/bash

# 定义一些路径
cwd=$( cd -- "$( dirname -- "${BASH_SOURCE[0]:-$0}" )" &> /dev/null && pwd )
BuildPath=$cwd/../build
# 用 find 查找 Ras2Client（优先 Release 目录）
apppath=$(find "$BuildPath" -type f -name Ras2Client 2>/dev/null | head -n 1)
appdir=$(dirname "$apppath")

# libs 目录相对于 src
tplpath="$appdir/../libs"
# 检查是否找到
if [[ -z "$apppath" ]]; then
    echo "❌ Ras2Client not found in $BuildPath"
    exit 1
fi
echo "✅ Found Ras2Client at: $apppath"
OutPath="$cwd/../output"
ConfigPath="$cwd/../config"
Qt_Base_Path="/home/liulei/DATA/qt6/6.9.2/"
QtLib=${Qt_Base_Path}/gcc_64/lib  # Qt的库路径
echo "tplpath is ${tplpath}"
QtPath="${Qt_Base_Path}/gcc_64/bin"
QtPlatformPlugins="${Qt_Base_Path}/gcc_64/plugins/platforms"  # Qt的platforms插件路径
conan export-pkg ${cwd}/../conanfile.py -f
echo "Begin packaging Ras2Client. Application path is : $apppath"

# 判断目标输出目录是否存在，若存在则清空
if [ -d "$OutPath" ]; then
    echo "$OutPath 目录已存在，清空内容..."
    rm -rf "$OutPath"/*
else
    echo "$OutPath 目录不存在，创建目录..."
    mkdir -p "$OutPath"
fi

# 复制配置文件到输出目录
cp -r $ConfigPath $OutPath/
cp $apppath $OutPath/

# 设置 Qt 的环境变量，确保 Qt 路径优先级更高
echo "Setting up environment variables for Qt..."

# 强制将 Qt 的路径放在环境变量的前面
export LD_LIBRARY_PATH=${QtLib}:${tplpath}:$LD_LIBRARY_PATH
export QT_QPA_PLATFORM_PLUGIN_PATH=$QtPlatformPlugins  # 设置平台插件路径
export QML_IMPORT_PATH=$Qt_Base_Path/gcc_64/qml
export QML2_IMPORT_PATH=$Qt_Base_Path/gcc_64/qml
# 设置Qt工具链路径
# export QTDIR=/opt/qt5.14.2/gcc_64
export PATH=${QtPath}:$PATH

# 使用 linuxdeployqt 打包
echo "Running linuxdeployqt..."

# 检查 linuxdeployqt 是否可用
if ! command -v $cwd/linuxdeployqt &> /dev/null
then
    echo "linuxdeployqt not found! Please make sure it's in the current directory."
    exit 1
fi

# 运行 linuxdeployqt 打包应用
echo "-----------$cwd/../src/UI/"
$cwd/linuxdeployqt  $OutPath/Ras2Client -appimage -no-strip -qmldir=$cwd/../src/UI/

# 打包完成后复制 setup.sh
cp $cwd/setup.sh $OutPath/
# 检查打包是否成功
if [ $? -eq 0 ]; then
    echo "Packaging completed successfully."
else
    echo "Packaging failed."
    exit 1
fi



echo "Packaging complete!"
