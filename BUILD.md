# 构建 ShakeCursor

需要 Windows、CMake 3.20+，以及 MSVC C++ 桌面构建工具或 LLVM-MinGW x64。

## MSVC

在 Visual Studio 开发者命令提示符中，进入本目录执行：

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

输出为 `build/Release/ShakeCursor.exe`；项目设置静态 C++ 运行库 `/MT`。

## LLVM-MinGW

将工具链的 bin 目录加入当前终端 PATH 后执行：

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-clang++ -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 2
```

输出为 `build/ShakeCursor.exe`。使用 `-static` 链接 C++ 运行库，Windows UCRT 和 Win32 系统 DLL 仍由操作系统提供。

本次交付使用 CMake 4.4.4、LLVM-MinGW 20261006 UCRT x64 / Clang 23.1.3 构建。发布时附带上一级目录中的许可证文件。

## 固定行为

- 16 ms 请求采样周期；32 条记录，最多 500 ms；至少 10 次轴向方向变化且平均速度至少 800 px/s；忽略不足 2 px 的方向变化。方向变化门槛相较初版翻倍，速度门槛不变。
- 默认最大 3 倍，150 ms 放大，最后一次满足触发条件的移动后保持 267 ms，再以 520 ms 缩回；静止样本不会续期。缩回使用 cubic-bezier(0.9, 0, 0.001, 1)，通过反解横坐标取得时间对应的曲线值。实际动画还受计时器调度影响。
- 缩放以原始光标为基准，以 1/30 倍为步长，最多 240 级，避免相邻相同尺寸的重复更新。
- 静态 .cur 从当前用户光标设置读取文件路径，优先加载文件内最大尺寸图像，用系统 GDI+ 高质量双三次插值生成放大帧；热点按运行前系统光标同比例计算。生成的帧在一次动画内缓存。无可用静态高分辨率图像时沿用原缩放方式。
- 使用 Raw Input 监听按键恢复，定时器检查五个鼠标键；不禁用原有输入、不安装钩子、不注入其他进程。
- 静态系统光标通过 CopyImage / SetSystemCursor 缩放，正常退出恢复。强制结束不保证恢复。

`gesture.h` 为小型识别器；`cursors.cpp` 负责光标资源；`main.cpp` 负责托盘、输入与动画。

`settings.cpp` 将等待百分比和自启动偏好保存至 HKCU/Software/ShakeCursor。等待提供五档，按 267 ms 基准四舍五入至整数毫秒。自启动默认为开启，通过 HKCU/Software/Microsoft/Windows/CurrentVersion/Run 的 ShakeCursor 值注册带引号的 EXE 路径；不需要管理员权限。关闭偏好会保留，正常退出不会取消自启动。0% 等待从当时实际放大倍率开始缩回，避免突然跳到 3 倍。

`cursor_image.cpp` 负责多尺寸 CUR 读取与透明图像重采样。额外依赖 Windows 内置的 gdiplus.dll 和 advapi32.dll，无需安装运行库。


最大尺寸保存为 HKCU/Software/ShakeCursor 的 SizePercent。五档为 50/100/150/200/300，100% 对应原始尺寸 3 倍，默认 100%。动画目标由此设置计算；缓存支持最大 9 倍。

