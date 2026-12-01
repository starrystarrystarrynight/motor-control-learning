# F28335 第一个 ePWM 实验：用普中例程跑通 PWM

> 目标：用普中官方例程 Example16 跑通 ePWM 输出，理解 TBPRD / CMPA / AQCTLA 三个核心寄存器。
> 这是电机控制理论闭环的第 3、4 步（上板子 + 看波形）。

## 环境确认（2026-12-01 已验证）

- CCS 6.1.3（`C:\ti\ccsv6`），C2000 编译器齐全
- XDS100 板载仿真器驱动 OK（Channel A/B 状态正常）
- 普中例程：`E:\DSP8233x_ProjectExample\DSP2833x_Example\`（50 个完整实验）
- 例程自带 ccxml：XDS100v1 + F28335，与硬件匹配

## 为什么选 Example16

`Example16_DSP2833x_Epwm_updown_AQ` 是 ePWM 系列最合适的入门实验：
- 增减计数模式（Up-Down Count）—— 产生对称 PWM，是 SPWM/SVPWM 的基础
- TBPRD=15000 → 150MHz / (2 × 15000) = **5kHz PWM**
- CMPA=7500 → **50% 占空比**
- 中断里翻转 LED3（累计 5000 次中断翻一次）→ 不需要示波器也能看到程序在跑

配套前置/后续实验（需要时回看）：
- Example14：ePWM 定时中断（理解中断机制）
- Example15：增计数模式 ePWM（更简单）
- Example17：死区配置（做 H 桥时必须）
- Example19：ePWM 控制直流电机（PWM → 实际转速）

## 实验步骤

### 第 1 步：复制工程到 CCS 工作区

不要直接改 E 盘原始例程，复制一份到工作区：

1. 打开 Windows 文件管理器，进入 `E:\DSP8233x_ProjectExample\DSP2833x_Example\`
2. 复制整个 `Example16_DSP2833x_Epwm_updown_AQ` 文件夹
3. 粘贴到 `C:\Users\Hongmin\ccs_workspace\`
4. 把复制后的文件夹重命名为 `F28335_ePWM_16`（可选，避免长名字）

> 路径不要有中文。原路径没中文，但复制到工作区更干净。

### 第 2 步：启动 CCS 并导入工程

1. 启动 CCS 6.1.3
2. Workspace Launcher 弹出时，Browse 选 `C:\Users\Hongmin\ccs_workspace`，点 OK
3. 菜单 `File` → `Import` → `General` → `Existing Projects into Workspace`
4. 点 Browse，选 `C:\Users\Hongmin\ccs_workspace\F28335_ePWM_16`
5. CCS 扫描到工程后勾选它，**不要**勾选 "Copy projects into workspace"
6. 点 Finish

### 第 3 步：验证目标配置

1. 左侧 Project Explorer 展开工程 → `targetConfigs` → `TMS320F28335.ccxml`
2. 双击打开，确认 Connection 是 XDS100v1，Device 是 TMS320F28335
3. 点 `Test Connection`，Console 显示 Success 即可

### 第 4 步：编译

1. 右键工程 → `Build Project`（Ctrl+B）
2. Console 显示 `Build Finished`，0 errors

> 如果 Debug 目录有旧编译产物导致怪错，先 `Project` → `Clean` 再 Build。

### 第 5 步：下载运行

1. 确认板子通电、仿真器 USB 已连接
2. 点 Debug 按钮（小虫子，或 F11），CCS 自动连接并加载 `.out`
3. 点 Run（F8）
4. **观察 LED3**：每隔约 1 秒翻转一次，说明程序在跑、中断正常

### 第 6 步：看波形

1. ePWM1A 输出在 **GPIO0**（EPWM1A 的默认复用引脚）
2. 示波器探头接 GPIO0，地线接 GND
3. 应看到 5kHz、50% 占空比方波
4. 改 `User/main.c` 里 `EPwm1A_SetCompare(7500)` 的值：
   - 改成 1500 → 占空比约 20%
   - 改成 12000 → 占空比约 80%
   重新编译下载，波形占空比跟着变

> 没示波器：用万用表测 GPIO0 电压，50% 占空比时约 1.65V（3.3V 的一半）；
> 改 CMPA 后电压变化也能验证 PWM 在输出。

## 代码对照（理解原理）

打开 `User/main.c`：

```c
InitSysCtrl();              // 系统初始化：PLL → 150MHz，使能外设时钟
InitPieCtrl();              // PIE 中断控制器初始化
InitPieVectTable();         // 中断向量表初始化
LED_Init();                 // LED 初始化
TIM0_Init(150, 200000);     // CPU0 定时器，200ms（本实验未用到）
EPWM1_Init(15000);          // ePWM1 初始化，周期 15000

while(1) {
    EPwm1A_SetCompare(7500); // 设置比较值 = 50% 占空比
}
```

打开 `APP/epwm/epwm.c`，三个核心寄存器：

| 寄存器 | 本例程值 | 作用 |
|--------|---------|------|
| `TBPRD` | 15000 | 决定频率：150MHz / (2 × 15000) = 5kHz（增减计数除2） |
| `CMPA` | 7500 | 决定占空比：7500 / 15000 = 50% |
| `AQCTLA` | ZRO=CLEAR, CAU=SET | 计数到 0 输出低，增计数到 CMPA 输出高 |

**这就是 PWM 产生的全部秘密**：计数器反复增减，比较值决定何时翻转输出。
后续学 SPWM 就是不断改 CMPA（按正弦表），学 SVPWM 就是同时改三相的 CMPA。

## 练习（做完基础后自己试）

1. 把 CMPA 改成 1500 和 12000，用万用表量 GPIO0 电压，验证与占空比成正比
2. 把 TBPRD 改成 7500，看频率怎么变（应变成 10kHz）
3. 读 `epwm.c` 里的中断函数，解释为什么 LED3 大约 1 秒翻转一次
4. 对比 Example15（增计数）和 Example16（增减计数）的波形差异

## 踩坑速查

| 现象 | 原因 | 排查 |
|------|------|------|
| Test Connection 失败 | 驱动/供电/USB 线 | 确认板子通电、换数据线 |
| 编译报缺少头文件 | Include 路径 | 例程自带完整路径，一般不出；如出，检查 .cproject 的 Include Options |
| 只有 LED 闪，量不到 PWM | 引脚接错 | GPIO0 = EPWM1A，查开发板原理图找测试点 |
| 想烧录 Flash 掉电不丢 | 当前是 RAM 调试 | 参考 Example43_Flash_led，后面再说 |
| 中文路径编译失败 | CCS 老版本问题 | 工作区路径不要有中文 |

## 备用：我的最小工程

`C:\Users\Hongmin\ccs_workspace\F28335_ePWM_min\` 是我写的不用任何库、纯寄存器操作的极简工程（源码已 push 到 `src/f28335_epwm_min.c`）。
如果普中例程编译遇到奇怪问题，可以用它对照——只有 80 行，更容易定位问题。
