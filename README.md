# STM32 智能手表 (watch)

基于 **STM32F103C8T6 + SSD1306 OLED** 的多功能手表项目，裸机开发（标准外设库），
包含完整的 Keil 工程与 GCC/VSCode 构建支持。

![首页](img/总.png)

## 功能

| 界面 | 说明 |
|---|---|
| 首页 | 年月日、时间（时:分:秒）、电量百分比与电池图标 |
| 菜单 | 8 项图标滑动轮播：返回 / 秒表 / 闹钟 / 手电筒 / 恐龙 / 日历 / 计算器 / 设置 |
| 秒表 | 开始 / 停止 / 清零 |
| 闹钟 | 设置开关与时间；板上无蜂鸣器，**到点用手电筒 LED 呼吸灯提醒 10 秒** |
| 手电筒 | LED 点亮 + 屏幕全白补光 |
| 恐龙游戏 | KEY1 跳跃、KEY3 中途退出、单障碍计分 |
| 日历 | 月历视图，当天反显，可切换月份 |
| 计算器 | 四则运算、清零、等号 |
| 设置 | 日期时间设置、屏幕亮度 5 档（掉电保存） |

## 硬件

| 项目 | 说明 |
|---|---|
| MCU | STM32F103C8T6（64 KB Flash / 20 KB RAM） |
| 显示 | SSD1306 128×64 OLED，软件 I2C（PB8=SCL, PB9=SDA） |
| 按键 | KEY1=PB1，KEY2=PA6，KEY3=PA4（**KEY3 兼电源键**） |
| 系统时钟 | HSE 8 MHz × PLL9 = 72 MHz |
| RTC 时钟 | LSE 32.768 kHz 晶振 |
| 手电筒 | PB15，低电平点亮 |
| 电源自锁 | PB13(CTL) 高电平维持供电，长按 KEY3 拉低关机 |
| 电池检测 | PA0/ADC1_IN0，R14=1k 串联 + R16=4k 下拉，PB12 低有效使能 |
| 下载调试 | SWD 四线（3V3 / SWDIO / SWCLK / GND） |

原理图截图见 [`img/`](img/)。

## 编译与烧录

### VSCode（推荐）

用 VSCode 打开本目录：

- `Ctrl+Shift+B` → **编译固件**
- `Ctrl+Shift+P` → `Tasks: Run Task` → **烧录到开发板** / **编译并烧录**

任务定义见 [`.vscode/tasks.json`](.vscode/tasks.json)，底层调用 `firmware/build.sh` 与 `firmware/flash.sh`。

### 命令行

```bash
bash firmware/build.sh     # 编译 → build/watch.{elf,hex,bin}
bash firmware/flash.sh     # 烧录（pyocd + ST-Link）+ 复位
```

依赖：

- [MSYS2](https://www.msys2.org/) 的 `arm-none-eabi-gcc`（`C:\msys64\ucrt64\bin`）
- `pyocd`（`pip install pyocd`，首次需 `pyocd pack -i STM32F103C8`）
- ST-Link 调试器

### Keil MDK

直接打开 [`源码/ADC电池电压检测&长按关机/Project.uvprojx`](源码/ADC电池电压检测&长按关机/Project.uvprojx) 编译下载。
（工程 `CreateHexFile=0`，产物为 `Objects/Project.axf`）

当前固件占用：**Flash 59704 B / 65536 B（91.1%）**，RAM 2132 B / 20480 B。

## 目录结构

```
watch/
├─ 源码/ADC电池电压检测&长按关机/   # 主工程源码（Keil 工程可直接打开）
│   ├─ Start/ Library/ System/ Hardware/ User/
│   └─ Project.uvprojx
├─ 源码/                            # 其他阶段性 Demo 工程（手电筒/秒表/水平仪/...）
├─ firmware/                        # GCC 构建支持：startup.c / vectors.s / 链接脚本 / 脚本
├─ build/                           # 编译产物（git 忽略）
├─ .vscode/                         # 编译、烧录任务与 IntelliSense 配置
├─ img/                             # 原理图截图
├─ 硬件资料/                         # 原理图 PDF + 嘉立创 EDA Pro 工程
├─ 说明文档.md                       # 详细说明文档（推荐先看）
├─ 源码审查报告.md                    # 代码审查记录
└─ 需求分析大纲.md                    # 需求拆解
```

> 源码文件为 **GBK/ANSI 编码**，在 UTF-8 编辑器里中文注释会显示乱码，但不影响编译。

## 硬件资料

| 文件 | 说明 |
|---|---|
| [SCH_Schematic1_2026-11-30.pdf](硬件资料/SCH_Schematic1_2026-11-30.pdf) | 完整原理图（PDF 导出版） |
| [ProPrj_STM32手表_2026-11-30.epro2](硬件资料/ProPrj_STM32手表_2026-11-30.epro2) | 嘉立创 EDA Pro 工程源文件，可用 [立创EDA Pro](https://pro.lceda.cn/) 打开 |

## 文档

- [说明文档.md](说明文档.md) — 目录结构、编译烧录、按键操作、硬件要点、改动记录、故障排查
- [源码审查报告.md](源码审查报告.md) — 原始代码的审查结论与问题清单
- [需求分析大纲.md](需求分析大纲.md) — 甲方需求拆解与硬件核对

## 已知限制

1. 电池供电时按复位键会断电（自锁电路特性），建议 Q1 栅极并 1 µF 或 3V3 加泄放电阻
2. 电池低于约 3.2 V 时 LDO 压差不足，OLED 可能起不来
3. 长按关机只在首页有效
4. 电量按 3.0~4.2 V 线性映射，锂电池放电曲线非线性，低电量段偏差较大
5. LSE 晶振负载电容 20 pF 偏大，起振约 0.85 秒；改 6~10 pF 可缩短到 100 ms 内
