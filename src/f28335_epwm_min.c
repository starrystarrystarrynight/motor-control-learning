// ============================================================
// F28335 最小 ePWM 实验：EPWM1A (GPIO0) 输出 50% 占空比方波
// 不依赖 controlSUITE / DSP2833x_Headers，纯寄存器操作
// 目标：理解 ePWM 三个核心寄存器 TBPRD / CMPA / AQCTLA
// ============================================================

// ---- 寄存器位定义（16 位）----
typedef unsigned short Uint16;
typedef volatile Uint16 *  volatile pUint16;

// 系统控制寄存器
#define PCLKCR1     (*(pUint16)0x701C)   // 外设时钟控制寄存器1
#define PLLSTS      (*(pUint16)0x7011)   // PLL 状态寄存器
#define PLLCR       (*(pUint16)0x7021)   // PLL 控制寄存器
#define WDCTRL      (*(pUint16)0x7029)   // 看门狗控制寄存器
#define WDKEY       (*(pUint16)0x7025)   // 看门狗密钥寄存器

// GPIO 寄存器（EALLOW 保护）
#define GPAMUX1     (*(pUint16)0x6F86)   // GPIO0-15 功能选择

// ePWM1 寄存器（基址 0x6800）
#define EPWM1_TBCTL   (*(pUint16)0x6800)  // 时基控制
#define EPWM1_TBPRD   (*(pUint16)0x6805)  // 时基周期（决定频率）
#define EPWM1_CMPA    (*(pUint16)0x6809)  // 比较值 A（决定占空比）
#define EPWM1_AQCTLA  (*(pUint16)0x680B)  // 动作限定（决定波形形状）

// EALLOW / EDIS 用汇编指令，保护寄存器写操作
#define EALLOW asm(" EALLOW")
#define EDIS   asm(" EDIS")

// PLL 配置：外部晶振 30MHz -> 150MHz CPU (PLLCR=10, 10*30/2=150)
#define PLLCR_VALUE  10

// ---------- 主函数 ----------
void main(void)
{
    // 1. 关闭看门狗（否则程序会不断复位）
    EALLOW;
    WDCTRL = 0x0068;      // 看门狗禁止
    EDIS;
    WDKEY = 0x0055;
    WDKEY = 0x00AA;

    // 2. 配置 PLL：30MHz * 10 / 2 = 150MHz
    EALLOW;
    PLLCR = PLLCR_VALUE;
    EDIS;
    while (PLLSTS & 0x0001) {}   // 等待 PLL 锁定

    // 3. 使能 ePWM1 时钟（PCLKCR1 的 bit0）
    EALLOW;
    PCLKCR1 |= 0x0001;    // EPWM1EN = 1
    EDIS;

    // 4. 把 GPIO0 配置为 EPWM1A 功能
    //    GPAMUX1 bit1:0 = 01 -> GPIO0 = EPWM1A
    EALLOW;
    GPAMUX1 &= 0xFFFC;    // 清掉 GPIO0 的 MUX 位
    GPAMUX1 |= 0x0001;    // 设为 01 = EPWM1A
    EDIS;

    // 5. 配置 ePWM1 时基
    //    150MHz CPU, TBPRD=7500, 增减计数 -> PWM 频率 = 150M/(2*7500) = 10kHz
    EPWM1_TBPRD = 7500;

    // TBCTL 配置：
    //   CTRMODE = 10 (增减计数, bit14:15)
    //   PHSEN   = 0  (禁相位加载)
    //   HSPCLKDIV = 000 (除1), CLKDIV = 000 (除1)
    EPWM1_TBCTL = 0x0002;   // 先写计数器模式为增减计数

    // 6. 比较值：50% 占空比
    EPWM1_CMPA = 3750;      // TBPRD 的一半

    // 7. 动作限定：增计数到 CMPA 时输出高，减计数到 CMPA 时输出低
    //    AQCTLA: CAU(bit4:5)=01 置高, CAD(bit6:7)=10 置低
    EPWM1_AQCTLA = 0x0060;  // CAU=01(SET), CAD=10(CLEAR)

    // 8. 程序停在这里，ePWM 硬件自动持续输出波形
    for (;;) {}
}
