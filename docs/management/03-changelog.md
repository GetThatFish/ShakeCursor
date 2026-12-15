# （3）逐版本迭代日志

> **文档层级**：项目管理 · 第 3 层（逐版本增量日志）
> **记录原则**：仅在版本验收收尾时按版本号追加“变更点 — 关键决策与理由 — 已排除的死路”，不重写或删改历史记录。

---

## v0.1.0-beta.1（2026-12-14 · commit `3545959`）

### 变更点

- 归集完整可构建工程至仓库根目录：补充 `src/`（9 个 C++17 核心源码文件）、`CMakeLists.txt`、`BUILD.md`、`app.*` 资源、6 份 `tests/` 测试源码、2 个 `scripts/` 辅助脚本及 `docs/verification/` 验证记录。
- 新增 `.gitignore` 与 `README.md`，修正 `tests/`、`scripts/make_icon.py` 与 `使用说明.md` 的相对路径引用。
- 通过 CMake + LLVM-MinGW Release 零警告构建及 `check_adjustment`（`FAILURES=0`）检查，创建公开仓库 `GetThatFish/ShakeCursor` 并发布 `v0.1.0-beta.1` Pre-release（附带 `ShakeCursor.exe`）。

### 关键决策与理由

- **二进制与源码分离**：通过 `.gitignore` 忽略 `*.exe` 与 `/build/`，仅将构建产物挂在 GitHub Release 附件中，避免仓库历史膨胀。
- **公开仓库合规裁剪**：剔除含第三方 macOS 光标渲染截图的 `清晰度对比.png` 与所有本地个人路径引用，仅保留代码、文档与公开可分发许可证文件。
- **保留原型代码不变**：本版不提前混入功能修改，将首轮合作产出的源码原封不动固化为可追溯基线。

### 已排除的死路

- 不在缺少源码与独立构建验证的情况下直接把仅含 `.exe` 的分发目录初始化为 Git 仓库。

---

## v0.1.1-beta.1（2026-12-15 · P0 修复版）

### 变更点

- 修复 `src/main.cpp` 中 `GetAsyncKeyState` 误检 `0x0001` 粘滞低位导致甩动被误打断的问题（新增 `isKeyDownState` 仅判断高位 `0x8000`）。
- 修正 `src/cursor_image.cpp` 的 Alpha 重采样管线：补齐 `A == 0` 脏 RGB 归零、手动预乘、GDI+ `PixelFormat32bppPARGB` 双三次插值、过冲钳位 `min(c, a)` 与反预乘还原 Straight BGRA。
- 修复 `src/cursors.h` / `src/cursors.cpp` 在 `SetSystemCursor` 失败分支的 `HCURSOR` 句柄泄漏，调整 `modified_` 仅在成功设置后置位，并在 `restore()` 失败时保留待恢复标记；提供仅用于测试注入的 `setApiHooks()`。
- 修复 `src/main.cpp` 运行时 `WM_TIMER` 瞬态失败直接弹窗并销毁窗口退出进程的问题，改为静默重置与空闲自动补恢复保活，并同步在 `WM_SETTINGCHANGE` 重置 `shrinking`。
- 补齐项目管理第 1～3 层文档（`docs/management/`）、P0 四阶段规则文档（`docs/specs/v0.1.1-p0-spec.md`）与独立验收程序 `tests/check_p0.cpp`。

### 关键决策与理由

- 实测本机 `.cur` 经 `LoadImageW + GetDIBits` 与系统 `CopyImage` 均返回 Straight Alpha BGRA（`HKCU:Arrow` 128×128 含 183 个 `RGB > A` 像素），因此必须在 GDI+ `PARGB` 重采样前后显式执行预乘与反预乘。
- 仅在启动初始化阶段保留失败弹窗退出，运行时 `WM_TIMER` 失败一律降级静默恢复，避免锁屏/UAC/全屏切换导致常驻工具意外退出。
- 通过可注入函数指针（默认直连 Win32 API）在 `tests/check_p0.cpp` 中完成 200 次真实失败路径的 `GetGuiResources` 零泄漏验证，不干扰桌面实时光标。

### 已排除的死路

- 排除把 `GetDIBits` 像素误当已预乘 `PARGB` 直接传入 GDI+ 的旧做法；
- 排除在本版顺手夹带 P1/P2 重构（如缓存架构重做、Raw Input 迁移、DPI 归一化），严守 P0 范围门禁。
