# 硬件文件说明

这些文件来自 **2026-11-23 原版 mini** 的 `Board1 / PCB1`。使用嘉立创 EDA 专业版 v4.1.78 的“导入专业版”功能打开 [原始工程](source/ESP32C3-mini-2026-11-23.epro2)，即可查看原理图、PCB 和工程中保存的元件定义。发布的 `.epro2` 与收到的原文件逐字节一致。

## 制板与装配

- 板框为 **30 × 30 mm**。设计叠层为双层 FR-4，标称厚度 1.6 mm。该版在嘉立创 EDA 的板图 DRC 中显示 0 项问题。
- [Gerber ZIP](fabrication/ESP32C3-mini-Gerber.zip) 包含顶底铜、阻焊、丝印、焊膏、板框、钻孔图和钻孔文件。镀孔和非镀孔分列。[IPC-D-356A 文件](fabrication/ESP32C3-mini-IPC-D-356A.d356)可用于电测和网表核对。
- [BOM](assembly/ESP32C3-mini-BOM.csv)和[贴片坐标](assembly/ESP32C3-mini-CPL.csv)保留原工程字段，以 UTF-8 CSV 提供。两表核对一致，覆盖 33 个 PCB 位号。贴片坐标采用毫米。
- 复刻已点亮的样板时，按[装配备注](assembly/NOTES.md)选 **R13 = 316 Ω**，并将 **C9、C10** 从贴装清单移除。

## 图纸与机械文件

- [原理图](drawings/ESP32C3-mini-Schematic.pdf)与[装配图](drawings/ESP32C3-mini-Assembly.pdf)均由嘉立创 EDA 导出。
- [DXF](mechanical/ESP32C3-mini-Outline.dxf)提供板框几何。[STEP](mechanical/ESP32C3-mini-Assembly.step)包含板体和原工程可导出的模型，其中可独立识别的元件模型是 USB-C 连接器。其他元件的平面位置可查装配图，结构限位请以实物尺寸为准。
