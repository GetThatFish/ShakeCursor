# 第三方来源

## ShakeToFindCursor

项目：https://github.com/0cch/ShakeToFindCursor

参考源码：https://github.com/0cch/ShakeToFindCursor/blob/main/main.cpp

读取时间：2026-10-19；参考 main 分支，未固定提交。原项目 Copyright (c) 2024 0CCh，MIT License，全文保存在 LICENSE.txt 和 licenses/ShakeToFindCursor-MIT.txt。

本实现改编方向反转/速度识别、原生光标复制缩放恢复，以及增长/保持/缩回思路；重新精简托盘和程序入口。主要调整：按时间保留最多 500 ms 移动记录、忽略微小方向噪声、禁止按键拖拽触发、Raw Input 按键恢复、单实例、托盘重建及 DPI 清单。未采用原项目自启动、管理员权限检查、日志和双监测模式。

未复制 bwya77/Windows-shake-to-find-cursor 的代码。未复制 Apple 的实现或图形资产；本程序不是 Apple 产品。应用图标为本项目绘制。

画质优化直接读取用户已安装的光标文件，不在 EXE 内嵌或分发 macOS pointers 主题。清晰度对比.png 是基于用户提供主题生成的本地测试对比图。

## 静态链接运行库

使用 LLVM-MinGW 工具链构建，包含 LLVM/Clang、libc++ 等运行库与 MinGW-w64 启动支持。相关许可见 licenses/LLVM.txt 和 licenses/MinGW-w64.txt。编译器本体未随程序分发。
