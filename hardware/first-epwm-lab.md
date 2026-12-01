# F28335 第一个 ePWM 实验：跑通 PWM 波形

> 目标：在普中 F28335 开发板上跑通 ePWM 输出，示波器看到 PWM 波形，改占空比能改变 LED 亮度/波形宽度。
> 这是电机控制理论闭环的第 3、4 步（上板子 + 看波形），也是所有后续实验的基础。

## 当前环境（已确认）

- CCS 版本：6.1.3（安装在 `C:\ti\ccsv6`）
- 仿真器：板载 XDS100（通过 FTDI 芯片，设备 ID `VID_0403&PID_A6D0`）
- 串口：板载 CH340（插上后会出现一个 COM 口）
- controlSUITE：尚未安装
- **注意**：当前开发板未连接电脑，以下所有操作从"插上板子"开始

## 步骤 0：硬件连接（先做这个）

1. 开发板上电：用 USB 线连接开发板的 **仿真器 USB 口**（通常标注 XDS100 或 JTAG）到电脑
2. 如果是普中开发板，可能有两个 USB 口：一个仿真器口、一个串口/供电口，按说明书都接上
3. 打开开发板电源开关（如果有）
4. 验收：设备管理器里出现 **TI XDS100 Channel A/B**（可能带黄色感叹号，正常）

## 步骤 1：装 XDS100 驱动

插上板子后如果 XDS100 带黄色感叹号（或状态 Unknown）：

1. 右键"此电脑" → 管理 → 设备管理器
2. 找到带感叹号的 `TI XDS100 Channel A` / `Channel B`
3. 右键 → 更新驱动程序 → "浏览我的计算机以查找驱动程序软件"
4. 浏览到：`C:\ti\ccsv6\ccs_base\emulation\drivers\ftdi_drivers\2.08.30\drv`
5. 勾选"包括子文件夹"，下一步，完成
6. **验收**：设备管理器里 XDS100 不再有感叹号，Channel A/B 状态正常

> 如果上面路径找不到驱动，用普中开发板配套光盘/资料里的 XDS100 驱动，那份是针对板子验证过的。
> 驱动装不上时先看 Windows 是否开了驱动签名强制（win10/11 有时需要临时禁用）。

## 步骤 2：装 controlSUITE（获取官方例程）

1. 下载：TI 官网搜索 `controlSUITE`，或直接用这个链接：
   `https://www.ti.com/tool/CONTROLSUITE`
2. 安装到默认路径 `C:\ti\controlSUITE`
3. 例程路径（装好后）：
   `C:\ti\controlSUITE\device_support\f2833x\v142\DSP2833x_examples\`
4. 本实验用这个例程：`epwm_updown_aq`（增减计数 + 动作限定，最适合入门）
5. **验收**：能找到 `DSP2833x_examples\epwm_updown_aq` 文件夹

> 替代方案：普中开发板配套资料里通常自带 ePWM 例程（针对板子引脚配置好了），可以直接用那个，跳过 controlSUITE。
> 建议两个都留着：官方例程学原理，普中例程对引脚。

## 步骤 3：建目标配置文件（.ccxml）

1. 打开 CCS，选一个工作区目录（如 `C:\Users\Hongmin\ccs_workspace`，**路径不要有中文**）
2. 菜单 `File` → `New` → `Target Configuration File`
3. 文件名填 `F28335_XDS100.ccxml`，Finish
4. 配置界面里：
   - Connection 选 `Texas Instruments XDS100USB Emulator`
   - Board or Device 选 `TMS320F28335`
5. 点右上角 `Save`
6. 点 `Test Connection` 测试
7. **验收**：Test Connection 显示成功（Success），能看到 `C28xx: GEL: ...` 之类的输出

> Test Connection 失败最常见原因：驱动没装好 / 板子没上电 / USB 线是只能充电的便宜线。

## 步骤 4：导入并编译例程

1. `Project` → `Import CCS Project`
2. Browse 选到：`C:\ti\controlSUITE\device_support\f2833x\v142\DSP2833x_examples\epwm_updown_aq`
3. 勾选 `Copy projects into workspace`（避免改坏原始例程）
4. Finish
5. 左侧 Project Explorer 里右键工程 → `Build Project`（或按 Ctrl+B）
6. **验收**：Console 里显示 `Build Finished`，0 errors

> 编译报"缺少头文件"：工程属性 → Build → C/C++ General → Paths and Symbols → Include 里添加
> `C:\ti\controlSUITE\device_support\f2833x\v142\DSP2833x_headers\include`
> 和 `C:\ti\controlSUITE\device_support\f2833x\v142\DSP2833x_common\include`

## 步骤 5：连接目标并加载程序

1. 点工具栏的 `Debug` 按钮（小虫子图标），CCS 会切换到 Debug 视图并连接目标
2. `Run` → `Connect Target`（如果没自动连上）
3. `Run` → `Load` → `Load Program`，选工程 `Debug` 目录下的 `.out` 文件
4. 加载完成后，点 `Run`（F8）让程序跑起来
5. **验收**：程序进入运行状态（CCS 显示 Running）

> RAM 调试用 `28335_RAM_lnk.cmd`，程序掉电丢失但下载快，适合学习阶段。
> Flash 烧录用 `F28335.cmd`，掉电不丢失，但下载慢，后面再说。

## 步骤 6：看波形（最关键的一步）

1. 用示波器探头接开发板引出的 ePWM 引脚（F28335 的 ePWM1A 是 GPIO0，查开发板原理图确认测试点）
2. 探头地线接板子 GND
3. 示波器调到你算的频率（例程通常 10kHz 或 1kHz，看 TBPRD 值反推）
4. **验收**：看到稳定的方波/三角波；改代码里的 `CMPA` 比较值重新编译下载，占空比跟着变

## 原理对照（做完实验回来读）

- `TBPRD`（时基周期寄存器）决定频率
- `CMPA`（比较寄存器）决定占空比
- `AQCTL`（动作限定控制）决定计数到什么值时输出高/低/翻转
- 增减计数模式（Up-Down Count）产生对称波形，是 SPWM/SVPWM 的基础

## 常见问题速查

| 现象 | 原因 | 排查 |
|------|------|------|
| XDS100 黄色感叹号 | 驱动没装 | 步骤 1，或用普中配套驱动 |
| Test Connection 失败 | 驱动/供电/USB 线 | 换数据线，确认板子通电 |
| 编译报缺少头文件 | Include 路径没配 | 步骤 4 的备注 |
| 断开仿真器后不跑 | 程序在 RAM 里 | 正常，学习阶段不用管 |
| 看不到波形 | 引脚接错/频率太高 | 查原理图确认测试点，降 TBPRD 频率 |
