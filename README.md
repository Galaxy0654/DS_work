# 扫雷数据结构课程项目

## 目录

```text
src/             游戏核心代码
assets/icons/    运行图标
vendor/ege/      精简后的 EGE 25.11 头文件与源码
tools/mingw64/   随包便携 MinGW-w64 工具链
scripts/         构建和打包脚本
build.bat        一键编译入口
CMakeLists.txt   可选的 CMake 构建配置
```

## 便携工具链

项目已经包含 WinLibs 便携版：

- GCC 16.2.0
- MinGW-w64 14.0.0 UCRT
- GNU Binutils
- CMake 4.4.2
- Ninja 1.13.2

构建脚本会优先使用 `tools\mingw64\bin\g++.exe`，不需要目标电脑安装 MSYS2、Visual Studio 或配置 MinGW 环境变量。

## 一键编译

在全新的 Windows 10/11 64 位系统中，双击：

```text
build.bat
```

脚本将：

1. 使用项目内 GCC 编译随包的 EGE 核心源码。
2. 生成 `build\bin\main.exe`。
3. 把图标复制到 `build\bin\assets\icons`。

也可以运行：

```powershell
.\scripts\build.ps1
```

编译并运行：

```powershell
.\scripts\build.ps1 -Run
```

程序已静态链接 GCC 和 C++ 运行库，只依赖 Windows 系统 DLL。

## 可选 CMake 构建

使用项目自带工具链：

```powershell
.\tools\mingw64\bin\cmake.exe -S . -B build\cmake -G Ninja `
  -DCMAKE_MAKE_PROGRAM="$PWD\tools\mingw64\bin\ninja.exe" `
  -DCMAKE_CXX_COMPILER="$PWD\tools\mingw64\bin\g++.exe"
.\tools\mingw64\bin\cmake.exe --build build\cmake
```

## 打包源码

```powershell
.\scripts\package.ps1
```

生成 `build\MinesweeperCourseProject.zip`。压缩包包含：

- 游戏源码与图标
- 精简 EGE 源码
- 便携 MinGW-w64 工具链
- 构建、CMake 和 VS Code 配置

下载得到的原始工具链压缩包位于 `tools\downloads`，不会进入最终分发包。

## 字体

界面优先使用“Source Han Sans SC”。目标电脑未安装该字体时，Windows 会自动回退到系统字体，不影响编译和运行。
