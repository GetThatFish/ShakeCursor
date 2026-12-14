# ShakeCursor

轻量级 Windows 10/11 系统托盘工具：快速甩动或打圈鼠标时临时放大系统光标，帮助你迅速定位指针位置（灵感源自 macOS「摇动鼠标指针以定位」）。

> [!NOTE]
> 当前 `v0.1.0-beta.1` 为初始 Beta 基线版本，保留首轮原型实现以供归档与后续重构优化。

## 主要特性

- **甩动 / 打圈触发**：在 500 ms 滑动窗口内满足方向反转次数与平均速度门槛时触发光标放大，静置或直线移动不会误触；按住鼠标按键时不触发，放大期间点击任意鼠标键立即恢复。
- **高分辨率光标重采样**：读取当前系统静态 `.cur` 方案中的最大尺寸图像，通过 GDI+ 高质量双三次插值缓存缩放帧并同步缩放热点（Hotspot）。
- **托盘设置持久化**：右键托盘图标可调整「缩小前等待」（0%–100%，基准 267 ms）、「最大放大尺寸」（50%–300%，基准 3 倍）与「开机自启动」，配置保存于 `HKCU\Software\ShakeCursor`。
- **轻量无依赖**：纯 C++17 + Win32 API + GDI+ 实现，静态链接 C++ 运行库，单实例运行，无联网与后台更新逻辑。

## 目录结构

- [`src/`](src/)：核心 C++17 源码与资源入口
- [`tests/`](tests/)：手势、动画曲线、清晰度、设置持久化与冒烟测试源码
- [`scripts/`](scripts/)：应用图标生成与预览对比辅助脚本
- [`docs/verification/`](docs/verification/)：集中检查验证记录
- [`使用说明.md`](使用说明.md)：面向用户的功能说明、验证范围与异常恢复指南
- [`BUILD.md`](BUILD.md)：MSVC 与 LLVM-MinGW 构建说明及行为参数说明
- [`THIRD_PARTY.md`](THIRD_PARTY.md) / [`LICENSE.txt`](LICENSE.txt)：第三方开源来源与 MIT 许可声明

## 快速构建

支持 Windows 平台 CMake 3.20+ 与 **MSVC** 或 **LLVM-MinGW x64**：

```powershell
# MSVC (x64 Native Tools Command Prompt)
cmake -S . -B build -A x64
cmake --build build --config Release

# LLVM-MinGW
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-clang++ -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 2
```

详细构建步骤与参数说明请参阅 [`BUILD.md`](BUILD.md)。
