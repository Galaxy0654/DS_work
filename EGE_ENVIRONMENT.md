# EGE 开发环境

## 当前配置

- EGE：25.11（官方源码，静态库）
- 编译器：MSYS2 UCRT64 GCC 16.2.0，x86_64，POSIX 线程，SEH 异常模型
- 编译器路径：`C:\msys64\ucrt64\bin\g++.exe`
- SDK 头文件：`ege/include`
- 静态库：`ege/lib/libgraphics.a`
- 官方源码：`third_party/xege`
- EGE 构建目录：`build/ege-v25.11-ucrt64-ninja`

原 `C:\mingw64` 工具链已不存在。项目脚本和 CMake 预设已改用 MSYS2 UCRT64，并自动把 `C:\msys64\ucrt64\bin` 加入本次构建的 `PATH`，确保 GCC 的 `cc1plus.exe` 能找到 UCRT64 运行库 DLL。

## 思源黑体

- 字体：Adobe Source Han Sans SC 2.005R
- 字重：ExtraLight、Light、Normal、Regular、Medium、Bold、Heavy
- 项目内备份：`fonts/source-han-sans-sc`
- 当前用户安装目录：`C:\Users\gxy74\AppData\Local\Microsoft\Windows\Fonts`
- 许可证：SIL Open Font License 1.1，见 `fonts/source-han-sans-sc/LICENSE.txt`

字体已注册到当前 Windows 用户的字体列表。EGE 中可以直接使用：

```cpp
setfont(30, 0, L"思源黑体");
```

其他字重可使用 `思源黑体 ExtraLight`、`思源黑体 Light`、`思源黑体 Normal`、`思源黑体 Medium` 和 `思源黑体 Heavy`。Bold 属于 `思源黑体` 字族的粗体样式。

已经打开的 VS Code 或图形程序需要重启后才能重新枚举新字体。

## 兼容性结论

已用 GCC 16.2.0 完整编译 EGE 25.11。CMake 的 C++17 与 AVX2 检测均通过，静态库架构确认为 `pe-x86-64`。基础 EGE、绘图窗口、AVX2 像素转换、静态链接和运行时均通过冒烟测试。

当前 `1.cpp` 已成功编译为 `build/bin/1.exe`。程序启动后能创建并保持响应图形窗口，且不需要复制额外的 `libstdc++-6.dll`、`libgcc_s_seh-1.dll` 或 `libwinpthread-1.dll`。

## 编译当前文件

在 VS Code 中打开一个 `.cpp` 文件，按 `Ctrl+Shift+B`，或运行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build-ege.ps1 -Source .\1.cpp
```

编译并运行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build-ege.ps1 -Source .\1.cpp -Run
```

输出文件默认位于 `build/bin`。脚本使用 `-static`，生成的程序不依赖项目外的 GCC 运行库 DLL。

## CMake 构建

VS 2022 自带的 CMake 可以直接使用：

```powershell
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --preset ucrt64-ege-release
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --build --preset ucrt64-ege-release
```

生成的示例程序位于 `build/cmake-ucrt64`。

## 头文件与链接

```cpp
#include <graphics.h>
```

手工编译时需要加入 `-Iege/include`、`-Lege/lib` 和以下库顺序：

```text
-lgraphics -luser32 -lgdiplus -lgdi32 -limm32 -lmsimg32
-lole32 -loleaut32 -lwinmm -luuid
```

推荐直接使用项目脚本或根目录 `CMakeLists.txt`，避免遗漏链接参数。
