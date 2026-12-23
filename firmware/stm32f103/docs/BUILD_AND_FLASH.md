# 在这台电脑上编译与后续烧录

## V1.0 正式版构建索引

工程与课程依赖继续留在本机，工程名 ML01-v03.uvprojx 沿用原设置，33 个工程条目已核对存在。固定入口读取其源文件清单，不依赖 IDE 上次的输出。默认 ML_STAGE=4，EDGES_PER_CLICK=4，ENCODER_SIGN=1，OLED_ADDRESS=0x3C。

- 标签 `v1.0.0`，固件源码提交 `159e2403ed8683c69ce0a2049d45f1e199256fd2`。ABOUT 首行显示 `ML-01 V1.0`。
- 正式构建为 `Objects/Lite-20261223-232126-739-2db137f2/ML01.hex`，同目录保留 map 和 AXF。HEX 文件 SHA256 为 `A6F89B710C0868BC9351FA12279B263622C946565ED30BE0651BD006B5CAB29D`。
- 有效数据 13,972 B，地址 0x08000000–0x08003693。按 1 KiB 分页，覆盖第 0–13 页（0x08000000–0x080037FF），末尾 364 B 应为 0xFF。
- 仅在获得本次操作授权并确认目标后进行写入。先备份、核验全部 14 页，仅擦除这 14 页，再写入、校验、回读整段并复位。用[正式版回归记录](TEST_REPORT.md)中的预期值核对。原 RC 的备份和回读记录应保留。

## 历史构建 · V1.0.6 RC

- 源码提交 `cd9da572fb2b566b9c214f3e1a57d7670537e335`，基线 `v0.4.4`。本机构建结果为 `Objects/Lite-20261223-224144-653-a72eccf7/ML01.hex`。
- HEX 文件 SHA256 为 `9DF8743A04247B51674EF7291BF11282FC3ACF232477BE173ED2CDBC28C2AA1D`。两次独立输出一致。[测试记录](TEST_REPORT.md)提供图像大小、内存和仿真结果。
- RC 镜像占用 0x08000000–0x08003697。按 1 KiB 分页为第 0–13 页，整页范围结束于 0x080037FF。此前稳定版只写过第 0–10 页，旧备份不能覆盖新增三页。
- 本候选已完成 14 页备份核验、擦写、校验回读和复位，详见[上板记录](TEST_REPORT.md)。后续实际写入须另行确认范围。GitHub 仅记录源码提交、重建方法、结果和哈希，HEX 及第三方工程资料在本地保存。

## 先分清两个按钮

**Build / Rebuild 只在电脑上生成文件。Download 会写芯片，可能覆盖板上原程序。** 下次写入前先核实接线、目标版本、旧程序保留需求和写入授权。准备工程与电脑测试都可以不插 ST-Link。

## 你现在已经有的文件

- 本机目录 `firmware/stm32f103`。双击该目录下 `ML01-v03.uvprojx` 可以看工程。V1.0 继续使用这个本地工程及原有源文件列表。工程名保留 v03，实际版本看 Git 分支和本次 HEX 校验值。
- 已成功生成的 HEX 在 `Objects/Lite-日期-时间-毫秒/ML01.hex`。同目录有调试用 AXF 和检查内存的 map。选有完整输出和成功记录的那次，失败的目录没有可用固件。
- 本机 µVision 默认的 MDK Plus 遇到许可证读取错误。**当前可用的是下面的 Lite 脚本**，直接调用同一套 Keil 安装中的 ARMCC 5、ARMASM、ARMLINK、FROMELF。无需改注册表或许可证。此版本 [MDK-Lite](https://www2.keil.com/limits) 有 32 KB 限制，本工程在限制内。

## 需要重编时

本机已准备好 Keil 工程。在数学机工作区根目录运行固定入口即可。对照[测试记录](TEST_REPORT.md)确认资源、地址、版本和 HEX。只有同一次构建的文件才应直接按记录核对哈希。

```powershell
C:\Users\fjccy\.codex\ml01-tools\ML01-R2.exe build
```

### 在已有课程模板的环境中复现

在资源管理器打开 `firmware\stm32f103`，点地址栏，输入 `powershell` 并回车。粘贴以下一行。脚本只编译，在 Objects 下新建独立输出目录，最后打印 HEX 路径和 SHA256。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Build-Lite.ps1
```

若从 GitHub 全新检出，首次构建会自动运行 `Prepare.ps1`。它在 `D:\stm32` 里找唯一的 `5-2*` 文件夹。本机匹配 `5-2选择编码器计次`。也可在第一次编译前指定原工程目录。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Prepare.ps1 -Course "D:\stm32\5-2选择编码器计次"
```

脚本保留 V0.2 工程。若已有 V0.3.1 工程，会补入缺少的 RelationAnalyzer 源文件与头文件条目。发现同名课程依赖内容不一致会停止。其他电脑需要自己已有的同版教学模板和支持 ARMCC 5 的 Keil。安装目录不同时给 `Build-Lite.ps1` 加 `-Keil "实际安装目录"`。本机不需要安装新软件。

### 手工集成时的核对项

1. 在 5-2 工程的副本上选择 STM32F103C8、Keil.STM32F1xx_DFP 2.2.0、ARMCC 5 和 C99。Flash 起点 `0x08000000`，大小 `0x10000`。RAM 起点 `0x20000000`，大小 `0x5000`。教学 SystemInit 假定 8 MHz 外部晶振、目标 72 MHz，先核对实物。
2. 保留 Start 下的 `startup_stm32f10x_md.s`、`core_cm3.c/.h`、`stm32f10x.h`、`system_stm32f10x.c/.h`。Library 保留全部课程 SPL 头文件，加入 `misc.c` 与 `stm32f10x_gpio.c`、`stm32f10x_exti.c`、`stm32f10x_rcc.c`。User 保留 `stm32f10x_conf.h`。
3. 加入本仓库 System、User、Hardware 下的 C 文件及头文件。不要同时编译示例 main、旧中断文件、Delay、旧 OLED、旧按键或旧编码器。当前 SysTick 和 EXTI0/1 由 `Board.c` 接管。
4. C/C++ 宏为 `STM32F10X_MD,USE_STDPERIPH_DRIVER`，包含路径为 `.\Start;.\Library;.\User;.\System;.\Hardware`。勾选 Create HEX File。IDE 使用目标芯片布局，脚本用等价的 `System/ML01.sct`。脚本读取工程源文件表，编译宏、优化和链接选项由脚本指定。改校准值统一在 `User/Config.h`。
5. IDE 授权正常时，可以用 Project → Rebuild all target files，检查 0 Error、输出时间和 `Objects/v03/ML01-v03.hex`。若遇 A9555E/C9555E R207，使用上面的 Lite 脚本，不能把旧输出当成当前成功构建。

## 电脑上复查，不接硬件

```powershell
.\tests\run.cmd
python .\tests\preview.py
python .\tests\check_hex.py "本次构建打印的完整 HEX 路径"
```

前两步使用本机 Visual Studio C 工具与 Python 3，打开最新的 `host-build/v10-*/preview.png` 看十二张放大图。最后一步用同目录 map 核对 HEX。网页回归测试在仓库根目录运行 `node tests/math.test.js`。

### 可选的纯软件 ARM 验证

本机已在 host-build/rc-emulation 隔离安装 Unicorn 2.1.4。执行下列命令时将两个参数换成本次 HEX 及对应宿主 preview.bin，HEX 同目录需有 map。使用本版本 tests/run.cmd 生成的同目录 preview.bin 和 about.bin。脚本加载镜像和 RW 数据后直接调用 ARM 应用入口，对照原有 12 帧、ABOUT 画面和双键返回路径。不会连接目标板。

```powershell
python .\tests\emulate.py "本次HEX路径" "本次preview.bin路径"
```

## 以后接线确认并允许写入时再做

1. 核对[接线单](WIRING.md)，确认原程序可覆盖或已单独保存。断电接 SWD 与地，按具体设备确认目标参考电压和单一供电。板子按对应说明设置为从主 Flash 启动。先只接已确认的屏幕。
2. 用现成的 Lite HEX 时，按 [Keil 官方 HEX 下载说明](https://www.keil.com/support/man/docs/uv4cl/uv4cl_fl_hexdownload.htm)新建独立的空下载工程，放在所选 HEX 所在目录。选 STM32F103C8，不添加启动文件。在 Options for Target → Output 将对象目录设为该 HEX 所在目录，Name of Executable 填 `ML01.hex`。此下载工程不用 Build。若 IDE 正常重建了源码工程，也可直接使用该成功构建的源码工程。
3. 打开 Options for Target → Debug，选择 ST-Link Debugger，在 Settings 中选择 SW。Utilities 使用对应调试驱动，检查 Flash Download 里有适配目标的 STM32F10x 中容量算法，范围覆盖本工程。选择按需擦除、Program、Verify。不要整片擦除或修改保护位。识别不到目标时先检查供电、共地、SWD 两线和端口，暂停写入。
4. 再次核对文件和板子，获准后才用 Flash → Download。观察日志中的实际文件名、编程成功和 Verify OK。按复位查看主菜单。无显示时断电，检查针序、供电、上拉、地址和控制器。不要靠反接或升压排查。
5. 断电后再加编码器和按键，按[验收表](TEST_REPORT.md)操作。需源码调试时使用与所烧固件一致的 AXF 和源文件，先关闭自动下载，确认调试设置不会改写 Flash。可观察 `app.f.curve[0].value[0]`、`app.stepIndex`、`stats`。暂停 CPU 会漏掉旋钮边沿，测速时不要打断点。

V0.2 历史实测使用 Keil Lite 构建和 OpenOCD 0.12.0 经 ST-Link V2 下载、回读、复位，结果见[测试记录](TEST_REPORT.md)。上面的 µVision 下载流程未在本机实测。
