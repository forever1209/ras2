#!/bin/bash

cwd=$( cd -- "$( dirname -- "${BASH_SOURCE[0]:-$0}" )" &> /dev/null && pwd )
BuildPath=$cwd/../build

apppath=$(find "$BuildPath" -type f -name Ras2Client 2>/dev/null | head -n 1)
appdir=$(dirname "$apppath")

tplpath="$appdir/../libs"
OutPath="$cwd/../output"
ConfigPath="$cwd/../config"

Qt_Base_Path="/home/liulei/DATA/qt6/6.9.2/"
QtLib="${Qt_Base_Path}/gcc_64/lib"
QtPath="${Qt_Base_Path}/gcc_64/bin"
QtPlatformPlugins="${Qt_Base_Path}/gcc_64/plugins/platforms"
QtQmlPath="${Qt_Base_Path}/gcc_64/qml"
QtResources="${Qt_Base_Path}/gcc_64/resources"

# ==========================
# 检查可执行文件
# ==========================
if [[ -z "$apppath" ]]; then
    echo "❌ Ras2Client not found!"
    exit 1
fi
echo "✅ Found Ras2Client at: $apppath"

# ==========================
# 创建输出目录
# ==========================
mkdir -p $OutPath
rm -rf $OutPath/*

# ==========================
# 拷贝可执行文件和配置
# ==========================
cp $apppath $OutPath/
cp -r $ConfigPath $OutPath/

# ==========================
# 设置 Qt 环境变量（保证 linuxdeployqt 能找到 qmake / 插件 / 库）
# ==========================
export PATH="$QtPath:$PATH"
export LD_LIBRARY_PATH="$QtLib:$tplpath:$LD_LIBRARY_PATH"
export QT_QPA_PLATFORM_PLUGIN_PATH="$QtPlatformPlugins"
export QML_IMPORT_PATH="$QtQmlPath"
export QML2_IMPORT_PATH="$QtQmlPath"

# ==========================
# 使用 linuxdeployqt 打包 Qt 库和插件（不处理 QML）
# ==========================
echo "Running linuxdeployqt (no QML)..."
$cwd/linuxdeployqt $OutPath/Ras2Client -appimage -no-strip

# ==========================l
# 手动拷贝 QML 文件
# ==========================
echo "Copying QML files..."l
mkdir -p $OutPath/qml

# 拷贝项目 QML
cp -r $cwd/../src/UI/*.qml $OutPath/qml/

# 拷贝 Qt 自带 QML 模块
cp -r $QtQmlPath/* $OutPath/qml/

mkdir -p $OutPath/libexec
cp $Qt_Base_Path/gcc_64/libexec/qt.conf $OutPath/libexec/
cp $Qt_Base_Path/gcc_64/libexec/QtWebEngineProcess $OutPath/libexec/
# QtQuick 相关库（包含软链接）
find $Qt_Base_Path/gcc_64/lib -maxdepth 1 \
  \( -type f -o -type l \) \
  -regex '.*/libQt6Quick.*\.so.*' \
  -exec cp -a {} $OutPath/lib \;

# QtMultimedia 相关库（包含软链接）
find $Qt_Base_Path/gcc_64/lib -maxdepth 1 \
  \( -type f -o -type l \) \
  -regex '.*/libQt6Multimedia.*\.so.*' \
  -exec cp -a {} $OutPath/lib \;
# Qt6WebEngineQuick
find $Qt_Base_Path/gcc_64/lib -maxdepth 1 \
  \( -type f -o -type l \) \
  -regex '.*/libQt6WebEngine.*\.so.*' \
  -exec cp -a {} $OutPath/lib \;

find $Qt_Base_Path/gcc_64/lib -maxdepth 1 \
  \( -type f -o -type l \) \
  -regex '.*/libQt6WebChannel.*\.so.*' \
  -exec cp -a {} $OutPath/lib \;

find $Qt_Base_Path/gcc_64/lib -maxdepth 1 \
  \( -type f -o -type l \) \
  -regex '.*/libQt6Positioning.*\.so.*' \
  -exec cp -a {} $OutPath/lib \;

# 拷贝 QtWebEngine 资源
echo "Copying QtWebEngine resources..."
cp -r $Qt_Base_Path/gcc_64/resources/ $OutPath/

cp -r $Qt_Base_Path/gcc_64/translations/qtwebengine_locales $OutPath/translations/
# ==========================
# 生成运行脚本
# ==========================
cat <<'EOF' > $OutPath/run.sh
#!/bin/bash
SCRIPT_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]:-$0}" )" &> /dev/null && pwd )
ps -ef | grep AliRtcCoreService | grep -v grep | awk '{print $2}' | xargs --no-run-if-empty kill -9

sudo chmod 666 /dev/hidraw*
export UI_LOG_LEVEL=DEBUG
export MANAGE_LOG_LEVEL=DEBUG
export LD_LIBRARY_PATH="/usr/lib/x86_64-linux-gnu/nss/:$SCRIPT_DIR/lib:$LD_LIBRARY_PATH"
export QT_QPA_PLATFORM_PLUGIN_PATH="$SCRIPT_DIR/plugins/platforms"
export QML_IMPORT_PATH="$SCRIPT_DIR/qml"
export QML2_IMPORT_PATH="$SCRIPT_DIR/qml"
export PATH="$SCRIPT_DIR/bin:$PATH"

"$SCRIPT_DIR/Ras2Client" "$@"
EOF

chmod +x $OutPath/run.sh

echo "✅ Packaging completed. Run $OutPath/run.sh to launch the app."
