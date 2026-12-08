# EGE 精简源码

本目录来自 EGE（Easy Graphics Engine）25.11：

- `include/`：公开头文件
- `src/`：构建静态库所需核心源码
- `LICENSE`：原始许可证

项目不使用相机模块，因此没有包含 `ccap` 子模块、示例、文档和测试资源。构建时直接编译 `src/*.cpp`。
