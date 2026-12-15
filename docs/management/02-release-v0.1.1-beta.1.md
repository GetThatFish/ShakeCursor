# （2）版本说明：v0.1.1-beta.1

> **文档层级**：项目管理 · 第 2 层（当前版本说明）
> **基线凭证**：基于 Git commit `3545959`（tag `v0.1.0-beta.1`）

## 本版交付范围

本版本仅聚焦修复 `v0.1.0-beta.1` 中已识别的 **4 项 P0 级正确性与稳定性缺陷**，并补齐对应的 P0 独立客观验收用例：

1. **P0-1**：修复 `GetAsyncKeyState` 误检粘滞低位 `0x0001` 导致的甩动手势误打断问题。
2. **P0-2**：修正 `cursor_image.cpp` 将 Straight Alpha（非预乘 BGRA）直接喂给 GDI+ `PixelFormat32bppPARGB` 的格式错配，建立完整的预乘→重采样→钳位→反预乘管线。
3. **P0-3**：修复 `SetSystemCursor` 失败分支的 `HCURSOR` 句柄泄漏，并优化 `restore()` 失败后的残留状态标记。
4. **P0-4**：修复运行时 `tick()` 单帧失败（如锁屏、UAC、全屏切换导致的瞬态受阻）直接弹窗并销毁窗口退出进程的问题，改为静默恢复与保活。

### 明确不含（留待后续 P1/P2 版本）

- 不重做多帧缓存架构与按需懒加载（P1）
- 不调整 `e.large` 热点量化来源（P1）
- 不迁移位移采样到 Raw Input / `WM_WTSSESSION_CHANGE` 监听（P1）
- 不调整 DPI 归一化手势阈值或托盘交互扩展（P2）

## 依赖前提

- **运行环境**：Windows 10 22H2 x64 / Windows 11 x64（依赖系统内置 `user32.dll`、`gdi32.dll`、`shell32.dll`、`gdiplus.dll`、`advapi32.dll`）。
- **构建环境**：CMake 3.20+，LLVM-MinGW x64（Clang / GNU Make）或 MSVC x64（C++17）。

## 可量化验收标准

| 编号 | 验收项 | 量化通过条件 |
| :--- | :--- | :--- |
| **AC-1** | 按键粘滞位不误打断 | 模拟“按过并已松开（仅保留 `0x0001` 位、高位 `0x8000 == 0`）”场景，连续甩动/维持放大 **0 次误触发重置**；仅当 `0x8000 != 0` 时立即重置。 |
| **AC-2** | Alpha 重采样无越界/渗色 | 对含半透明高亮抗锯齿边缘的 Straight BGRA 输入（如 `RGB > A` 像素）与实测 `.cur` 重采样后：输出 32bpp 像素中 `A == 0` 处 `R=G=B=0`，不透明内部 RGB 误差 ≤ 1，半透明边缘像素与参考实现无明显溢色/黑边异常（且输出格式严格与 Windows `CreateIconIndirect` 消费契约一致）。 |
| **AC-3** | 失败态零泄漏与进程保活 | 注入 `SetSystemCursor` / `GetCursorInfo` 失败连续运行 **200 次**：进程保持存活（不弹窗、不销毁窗口），进程 `GR_GDIOBJECTS` 与 `GR_USEROBJECTS` 句柄净增量 **== 0**；阻断解除后 `restore()` 能自动完成光标还原。 |
| **AC-4** | 构建与全量回归 | Release 构建 **0 错误、0 警告**；原有 `check_adjustment` 与新增 P0 专项验收程序均输出 `FAILURES=0`。 |
