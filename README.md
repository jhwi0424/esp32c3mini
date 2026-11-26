# ESP32-C3 Mini 带屏开发板

一块 30 × 30 mm 的双层开发板，使用 ESP32-C3-MINI-1-N4 模组。USB-C 提供 5 V 电源和芯片原生 USB Serial/JTAG。板上有 BOOT、RST 按键、9 针 GPIO 扩展口和 21 针 LCD 排线座。

![ESP32-C3 Mini 实物通过 USB-C 供电，GC9A01 屏显示彩条](docs/prototype.jpg)

## 已验证的配置

- **PCB**：2026-11-23 的原版 mini，使用本仓库提供的嘉立创 EDA 专业版工程。
- **屏幕**：闲鱼「屏友」的 1.54 寸、240 × 240 TFT 屏，GC9A01 驱动，4 线 SPI，21 针 FPC，0.3 mm 间距。适配其他屏幕时请核对排线的触点方向和引脚定义。
- **背光**：实物样板将 **R13 换成 316 Ω（0603）**。原版工程中的设计值保持原样，复刻本样板时按 [装配备注](hardware/assembly/NOTES.md) 选料。
- **固件**：上电初始化屏幕、写入一帧彩条，然后保持画面和背光。实物已验证点亮。

## 文件

| 用途 | 路径 |
| --- | --- |
| 修改原理图与 PCB | [嘉立创 EDA 专业版原工程](hardware/source/ESP32C3-mini-2026-11-23.epro2) |
| 查阅原理图和 PCB 图纸 | [原理图 PDF](hardware/drawings/ESP32C3-mini-Schematic.pdf) · [PCB 装配图 PDF](hardware/drawings/ESP32C3-mini-Assembly.pdf) |
| 制作裸板 | [Gerber 与钻孔 ZIP](hardware/fabrication/ESP32C3-mini-Gerber.zip) · [IPC-D-356A 电测网表](hardware/fabrication/ESP32C3-mini-IPC-D-356A.d356) |
| 采购元件和装配 | [BOM](hardware/assembly/ESP32C3-mini-BOM.csv) · [贴片坐标](hardware/assembly/ESP32C3-mini-CPL.csv) · [装配备注](hardware/assembly/NOTES.md) |
| 机械集成 | [STEP 装配模型](hardware/mechanical/ESP32C3-mini-Assembly.step) · [DXF 板框](hardware/mechanical/ESP32C3-mini-Outline.dxf) |
| 编译固件 | [ESP-IDF 工程入口](CMakeLists.txt) · [LCD 测试程序](main/screen_test.c) |

制造参数和导出说明见 [硬件文件说明](hardware/README.md)。预编译固件与校验值见 [GitHub Releases](https://github.com/jhwi0424/esp32c3mini/releases)。

## LCD 与扩展接口

| LCD 信号 | FPC2 脚位 | 板上连接 |
| --- | --- | --- |
| LEDK | 1 | 经 R13 接 Q1，GPIO10 高电平打开背光 |
| MOSI | 4 | GPIO6 |
| SCLK | 5 | GPIO4 |
| D/C | 6 | GPIO7 |
| CS | 7 | GPIO5 |
| RESET | 8 | 与 ESP32-C3 的 EN 共用 |
| 3.3 V | 9、10、11、20、21 | 3V3 |
| GND | 2、17、18 | GND |

FPC1 引出 GPIO0、GPIO1、GPIO3、UART0、3.3 V 和 GND。使用 UART0 时，第 6 脚是板端 **RX（GPIO20）**，第 7 脚是板端 **TX（GPIO21）**，第 1、9 脚是 GND。接 3.3 V 电平的串口适配器时，TX/RX 交叉连接并共地。

## 编译与烧录

固件在 ESP-IDF v6.0.2 下构建。打开已激活 ESP-IDF 的终端，在仓库根目录执行：

```sh
idf.py set-target esp32c3
idf.py build
idf.py -p COM23 flash
```

将 `COM23` 改为本机识别出的 ESP32-C3 端口。手动进入下载模式时，按住 BOOT，短按 RST，再松开 BOOT。烧录完成后单按 RST，从 Flash 启动。若 USB 串口无法通信，可用同一 USB-C 接口上的内置 JTAG 烧录。本样板已通过 OpenOCD 的 `board/esp32c3-builtin.cfg` 成功写入并校验。

烧录 Release 中的 `gc9a01-screen-test-flash.bin` 时，写入地址为 `0x0`。该镜像包含引导程序、分区表和测试固件。

首块板的 USB-C 焊接处曾有 D+、D− 连锡，修复后 Windows 正常枚举。若 5 V 指示灯亮但系统找不到设备，可先检查 USB1、R9 和 R10 的信号路径。

## 许可

- 原创 PCB 与制造资料使用 [CERN-OHL-P-2.0](LICENSES/CERN-OHL-P-2.0.txt)。
- 固件使用 [Apache-2.0](LICENSES/Apache-2.0.txt)。GC9A01 寄存器初始化参数来自 [Espressif 的 GC9A01 驱动](https://github.com/espressif/esp-bsp/tree/master/components/lcd/esp_lcd_gc9a01)，保留原版权和许可声明。
- 实拍由项目作者提供。照片中的芯片、屏幕和第三方标识归各自权利人。

硬件设计与实物验证 · [jhwi0424](https://github.com/jhwi0424)
