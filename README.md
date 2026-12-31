# 糯米 · Windows 桌面猫咪指针

糯米会跟着毛线球跑。拖动真实文件时，猫咪会用前爪推着文件图标，转弯和停下时保留一点惯性。

**[下载 Windows x64 安装包](https://github.com/3276401703-design/NuomiCursor/releases/latest/download/Nuomi-Setup-x64.exe)**　·　[免安装版](https://github.com/3276401703-design/NuomiCursor/releases/latest/download/Nuomi.exe)　·　[历史版本](https://github.com/3276401703-design/NuomiCursor/releases)

## 使用

1. 运行 Nuomi-Setup-x64.exe，点击安装。完成时默认勾选「立即启动糯米」。缺少 WebView2 时，安装程序将通过微软官方引导程序联网补装。
2. 双击桌面或开始菜单里的「糯米」，在同一面板中选择「启动糯米」或「恢复系统鼠标」。关闭面板会保留当前状态。免安装版双击 Nuomi.exe 即可打开面板。
3. 按 F9 临时隐藏或显示。按 Ctrl + Shift + Q 退出并恢复原指针。要卸载时，先关闭控制面板，再从 Windows 设置的应用列表卸载糯米。

## 兼容性

面向 Windows 10/11 x64，使用 [Microsoft Edge WebView2 运行时](https://developer.microsoft.com/microsoft-edge/webview2/) 和支持 WebGL 2 的图形环境。已实机验证 Windows 11 x64、125% 缩放、165 Hz。Windows 10、混合 DPI 多屏和其他显卡尚待验证。实际绘制速度受屏幕刷新率、显卡及系统负载影响。

安装目录为 %LOCALAPPDATA%\Programs\NuomiCursor。WebView2 缓存和运行日志保存在 %LOCALAPPDATA%\NuomiCursor，卸载后可手动清理。命令行参数 --show 启动或显示，--quit 退出并恢复指针。

## 真实文件跟随

在桌面或文件资源管理器按住文件拖动。程序用 DWM 实时显示资源管理器的拖动图像，用弹簧模型计算落后距离，让猫爪跟随预览边缘。静止间隔约 54 个逻辑像素，快速移动时最多约 235 个逻辑像素。转身与蹬腿使用原 HTML 动作。松开时 Windows 按指针位置决定放置目标，猫爪位置仅用于动画。

在同一桌面外壳进程的 SysDragImage 出现时，程序把原拖动预览暂时调到窗口底层，仅在原预览附近合成带图标的局部桌面画面，避免重复显示。程序通过 SHELLDLL_DefView 和 SysListView32 定位图标所在窗口。图标与壁纸分层时同时使用两层，识别失败时保留系统拖动预览。局部画面支持鼠标穿透，拖动结束即撤销。预览图标与文字由 Windows 生成。多选、缩略图和不同缩放比例下猫爪位置可能略有偏差。没有可映射预览的应用会退回普通跟随。

## 开发

安装 Visual Studio 2022 的 C++ 桌面开发组件和 Windows SDK。使用 PowerShell 7 执行 native\installer.ps1 构建安装包和单文件版。构建脚本会校验 NSIS 工具包的 SHA-256 和微软 WebView2 引导程序的数字签名。仅构建单文件版可运行 native\package.cmd，开发版使用 native\build.cmd。首次构建通过 NuGet 下载并校验 WebView2 SDK。native\page.ps1 从 assets\pet.html、bridge.html 和 follow.js 生成桌面页面。惯性参数位于 native\mirror.h。

按住文件约 215 毫秒后开始异步识别桌面或资源管理器里的文件项。猫靠近后双爪支撑，后腿在受力时交替蹬地。后腿独立步态位于 native\follow.js，前爪位置由原模型控制。

## 全刷新率绘制

本地页面按显示器刷新率请求鼠标采样，WebView2 传输最新位置。糯米显示时，每次 requestAnimationFrame 回调均绘制，静止、慢移和拖动使用同一节奏。静止时跳过重复的鼠标位置消息。拖动弹簧使用单调高精度时钟。

检测到 Windows 报告的全屏 Direct3D 游戏，或 Unity、Unreal、GLFW 等常见游戏窗口覆盖整个显示器时，自动隐藏糯米并恢复系统箭头。切回桌面后自动恢复。特殊窗口类的无边框游戏可能需要用 F9 手动切换。手动隐藏后，退出游戏仍会保持隐藏。

native\fullscreen.h 包含全屏识别逻辑。启动 Nuomi.exe --bench 会在 bench.log 记录每段时间的绘制次数 full、输入次数 samples 和拖动统计。drawHz 是动画绘制入口的执行频率，raf 是动画回调，input 是页面收到的位置样本，stale 是两次动画回调之间未收到新样本的帧数。屏幕实际呈现与输入设备延迟需要另行测量。
