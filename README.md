# 扫雷数据结构课程项目

## 目录

```text
src/             游戏核心代码
assets/icons/    运行图标
vendor/ege/      精简后的 EGE 25.11 头文件与源码
scripts/         构建和打包脚本
build.bat        一键编译入口
CMakeLists.txt   可选的 CMake 构建配置
```

项目不依赖旧的 `libgraphics.a`。每次编译都会使用目标电脑上的 MinGW-w64 重新编译随包的 EGE 核心源码，因此不会受到原开发机编译器 ABI 的影响。

## 编译要求

- Windows 10/11 64 位。
- 64 位 MinGW-w64，GCC 支持 C++17。
- `g++` 位于 `PATH`，或位于以下常见目录：
  - `C:\msys64\ucrt64\bin`
  - `C:\msys64\mingw64\bin`
  - `C:\mingw64\bin`
  - `tools\mingw64\bin`

如果希望完全免安装编译器，可把便携版 MinGW-w64 放到项目的 `tools\mingw64`，构建脚本会自动识别。

## 一键编译

双击：

```text
build.bat
```

或执行：

```powershell
.\scripts\build.ps1
```

编译并运行：

```powershell
.\scripts\build.ps1 -Run
```

输出：

```text
build\bin\main.exe
build\bin\assets\icons
```

`main.exe` 已静态链接 GCC 和 C++ 运行库，不需要额外复制 MinGW DLL。

## 可选 CMake 构建

```powershell
cmake -S . -B build\cmake -G "Ninja"
cmake --build build\cmake
```

## 打包源码

```powershell
.\scripts\package.ps1
```

生成 `build\MinesweeperCourseProject.zip`，只包含源码、资源、EGE 必要源码和构建脚本，不包含本机构建缓存或字体副本。

## 字体

界面优先使用“Source Han Sans SC”。目标电脑未安装该字体时会由 Windows 自动回退到系统字体，不影响编译和运行。
