# CRC 学习笔记

> 适用工程：LKS32MC07x 系列 CRC0 示例工程 <code>006_CRC</code>  
> 目标器件：<code>LKS32MC071CBT8</code>，ARM Cortex-M0，小端  
> 主要依据：当前工程源码、Keil 工程配置、CRC/系统时钟复位手册，以及本次理解检查中已经讨论并确认的内容。

## 阅读与验证边界

本文把结论分成四类：

- **源码已确认**：能从当前 target 实际编译的源码中直接找到依据。
- **手册已说明**：来自工程内的 Markdown 版芯片用户手册；该文件本身声明正式内容应以厂商正式手册为准。
- **静态推断**：根据源码和 CRC 参数可以推导，但没有在真实目标板上验证。
- **尚未确认**：当前工作区缺少实现或尚未进行硬件测试，不能写成确定事实。

当前没有进行 ARMCC 5 编译、烧录和目标板运行，因此本文不能声明硬件验证通过。

## 1. CRC 是什么

### 1.1 工程角度

CRC（Cyclic Redundancy Check，循环冗余校验）是一种数据检错方法。发送端根据原始数据和约定的 CRC 模型计算一个校验值；接收端对收到的数据执行相同计算，并将计算值与收到的 CRC 值比较。

在当前工程中：

- 输入数据是 <code>u8 crc_data[5] = {1, 2, 3, 4, 5};</code>。
- CRC0 外设负责执行 CRC 运算。
- <code>main()</code> 只计算并保存多种模型的 CRC 值。
- 当前示例没有把计算结果与期望值比较，因此它是“CRC 计算示例”，还不是完整的“CRC 校验通过/失败判断”。

若要真正进行校验，还要比较：

1. 本地计算出的 CRC 值；
2. 协议报文携带的 CRC，或预先确认的标准参考值。

### 1.2 CRC 能检测什么

CRC 用于发现数据传输或存储过程中出现的意外变化。它对单比特错误、部分多比特错误和突发错误具有检出能力，但具体能检测哪些错误模式，取决于生成多项式、数据长度和完整模型参数。

### 1.3 CRC 不能解决什么

CRC 不能替代以下机制：

- **不能自动纠正数据**：当前工程只生成 CRC 值，不定位和修复错误。
- **不能证明数据来源可信**：攻击者可以修改数据后重新计算 CRC。
- **不能替代加密、签名或消息认证码**。
- **不能保证检测所有可能错误**：不同数据可能出现相同 CRC，即 CRC 碰撞。
- **不能仅凭软件参考值证明真实硬件正确**：时钟、复位、寄存器访问仍需目标板验证。

### 1.4 CRC 与 Checksum

二者都生成较短的检查值，用于发现数据变化，但计算规则不同：

- CRC 把比特串看成多项式，在模 2 运算下求余数。
- Checksum 是一类更宽泛的方法，常见实现会使用普通加法、反码加法等；具体定义取决于协议。
- 当前 <code>006_CRC</code> 工程没有实现 Checksum，因此不能用本工程代码比较二者的具体运行结果。
- 二者通常都不是安全认证算法。

## 2. CRC 的核心思想

### 2.1 先从 MCU 工程角度理解

对 MCU 工程师而言，一次 CRC 计算可以先理解为一个有内部状态的流水过程：

1. 确定输入字节流及顺序。
2. 选择 CRC 模型。
3. 配置位宽、多项式、初始值和反转方式。
4. 复位 CRC 的累计状态。
5. 按顺序把每个字节写入 CRC 数据寄存器。
6. 硬件每收到一个字节，就基于前一状态继续移位和异或。
7. 读取硬件结果。
8. 应用 <code>XOROUT</code>，并按位宽对齐。

因此，CRC 不只是“把所有字节相加”。输入顺序、每个字节内部的位顺序和初始状态都会影响结果。

### 2.2 数学含义

CRC 把二进制数据看作系数只可能为 0 或 1 的多项式。例如：

~~~text
1010111
~~~

对应：

~~~text
x^6 + x^4 + x^2 + x + 1
~~~

CRC 的除法是模 2 除法。在模 2 运算中：

~~~text
0 XOR 0 = 0
0 XOR 1 = 1
1 XOR 0 = 1
1 XOR 1 = 0
~~~

加法和减法都没有进位或借位，本质上都可用按位 XOR 完成。把信息多项式左移若干位，再除以生成多项式，得到的余数就是 CRC 校验值的核心。

### 2.3 XOR 与按位与不能混淆

当前驱动的结果处理语句是：

~~~c
val = REG32(&CRCx->DR) ^ CRC_XOROUT;
~~~

- <code>^</code> 是按位异或。
- <code>&</code> 才是按位与。

例如：

~~~text
0x1234 ^ 0xFFFF = 0xEDCB
~~~

## 3. CRC 模型六大参数

当前工程用 <code>CRC_InitTypeDef</code> 保存六个模型参数：

~~~c
typedef struct
{
    u32 POLY;
    u32 INIT;
    u32 XOROUT;
    u8  REFIN;
    u8  REFOUT;
    u8  WIDTH;
    u8  null;
} CRC_InitTypeDef;
~~~

六个参数共同定义一个 CRC 模型。模型名称相同并不自动保证实现相同，必须逐项核对这些参数以及实际位处理规则。

### 3.1 WIDTH：结果位宽

**是什么**

<code>WIDTH</code> 指 CRC 结果的有效位数，例如 8、16 或 32 位。

**为什么需要**

它决定 CRC 状态寄存器使用多少有效位、生成多项式的宽度，以及最终返回值怎样对齐。

**改变后会发生什么**

相同数据和其他参数不变时，改变位宽就会得到不同模型和不同结果。

**当前工程映射**

<code>WIDTH</code> 写入 <code>CRC0_CR[5:4]</code>：

~~~c
CRC0_CR = ... | (u32)(this->WIDTH << 4);
~~~

寄存器编码不是实际位数：

| 宏 | 编码 | 含义 |
|---|---:|---:|
| <code>CRC_WIDTH_32</code> | 0 | 32 位 |
| <code>CRC_WIDTH_16</code> | 1 | 16 位 |
| <code>CRC_WIDTH_8</code> | 2 | 8 位 |
| <code>CRC_WIDTH_7</code> | 3 | 7 位 |

<code>CRC_Init()</code> 也允许传入实际位数 7、8、16、32；当 <code>WIDTH &gt; 3</code> 时，会通过 <code>switch</code> 转换成寄存器编码。未识别的实际位数会落入 <code>default</code>，被改成 <code>CRC_WIDTH_8</code>。

**工程实例**

MODBUS 使用：

~~~c
CRC_InitStruct.WIDTH = CRC_WIDTH_16; /* 编码值 1 */
~~~

### 3.2 POLY：生成多项式

**是什么**

<code>POLY</code> 是生成多项式的寄存器表示。

**为什么需要**

它定义模 2 除法使用的规则，是不同 CRC 模型之间最重要的区别之一。

**改变后会发生什么**

即使输入数据、位宽和初值不变，改变多项式通常也会改变最终 CRC。

**当前工程映射**

~~~c
CRC0_POL = this->POLY;
~~~

**工程实例**

MODBUS 分支使用：

~~~c
CRC_InitStruct.POLY = 0x8005;
~~~

一些最低位优先的软件 MODBUS 实现使用 <code>0xA001</code>。<code>0xA001</code> 是 <code>0x8005</code> 的 16 位反射形式：

~~~text
0x8005 = 1000 0000 0000 0101
反转后 = 1010 0000 0000 0001 = 0xA001
~~~

因此不能只比较多项式字面值；还必须比较算法按最高位还是最低位处理，以及 <code>REFIN/REFOUT</code> 规则。

### 3.3 INIT：初始状态

**是什么**

<code>INIT</code> 是一段新数据开始计算时的 CRC 初始值。

**为什么需要**

CRC 是有状态的累计计算。若不重新建立初始状态，后一段独立报文会接着前一段结果继续算。

**改变后会发生什么**

同一数据使用不同初始值会得到不同 CRC。

**当前工程映射**

~~~c
CRC0_INIT = this->INIT;
~~~

**工程实例**

MODBUS 使用：

~~~c
CRC_InitStruct.INIT = 0xFFFF;
~~~

手册说明，向 <code>CRC0_CR.RESET</code> 写 1 会把 <code>CRC0_INIT</code> 复位为 <code>0xFFFFFFFF</code>。所以当前驱动先设置 <code>RESET</code>，再写模型要求的 <code>INIT</code>。如果顺序反过来，模型初值会被复位动作覆盖。

### 3.4 REFIN：输入反转

**是什么**

<code>REFIN</code> 决定输入数据进入 CRC 运算前是否进行位反转。

**为什么需要**

不同协议对位处理方向的定义不同；该参数让同一个硬件框架适配不同模型。

**改变后会发生什么**

输入的位处理顺序改变，CRC 结果也会改变。

**当前工程映射**

~~~c
CRC0_CR = ... | (u32)(this->REFIN << 8);
~~~

在当前模型中，<code>ENABLE</code> 的值为 1，对应 <code>CRC0_CR[9:8] = 01b</code>，即按字节反转每个字节内部的位。

**工程实例**

MODBUS 使用 <code>REFIN = ENABLE</code>。字节顺序仍为：

~~~text
0x01, 0x02, 0x03, 0x04, 0x05
~~~

但每个字节内部的位会反转。例如：

~~~text
0x01 = 0000 0001b
反转 = 1000 0000b = 0x80
~~~

<code>REFIN</code> 不会把 <code>{1,2,3,4,5}</code> 变成 <code>{5,4,3,2,1}</code>，也不能用于修正大小端字节序。

### 3.5 REFOUT：输出反转

**是什么**

<code>REFOUT</code> 决定 CRC 编码输出前是否进行位反转。

**为什么需要**

它用于匹配模型规定的输出位顺序。

**改变后会发生什么**

输出位序和有效数据在 <code>CRC0_DR</code> 中的位置会变化。

**当前工程映射**

~~~c
CRC0_CR = (u32)(this->REFOUT << 12) | ...;
~~~

手册对 <code>REV_OUT_TYPE</code> 的描述是对完整 32 位结果反转：

~~~text
b[31] = b[0], b[30] = b[1], ...
~~~

因此，当 8 位或 16 位模型启用 <code>REFOUT</code> 后，有效结果位于 <code>CRC0_DR</code> 的高位。当前驱动在返回前执行：

~~~c
if (CRC_InitStruct.REFOUT)
{
    switch (CRC_InitStruct.WIDTH)
    {
        case CRC_WIDTH_8:
            val >>= 24;
            break;
        case CRC_WIDTH_16:
            val >>= 16;
            break;
    }
}
~~~

这个右移只是位置对齐，不是再次进行 CRC 算法。

### 3.6 XOROUT：结果异或值

**是什么**

<code>XOROUT</code> 是读取 CRC 结果后应用的最终按位异或掩码。

**为什么需要**

一些标准模型要求在核心 CRC 余数上再执行固定异或。

**改变后会发生什么**

核心余数不变，但最终对外结果会改变。

**当前工程映射**

本驱动没有把 <code>XOROUT</code> 写入硬件寄存器，而是保存到文件级静态变量：

~~~c
static u32 CRC_XOROUT = 0;
~~~

读取 <code>CRC0_DR</code> 后由软件完成：

~~~c
val = REG32(&CRCx->DR) ^ CRC_XOROUT;
~~~

当前代码只要 <code>WIDTH == CRC_WIDTH_16</code>，就把掩码放到高 16 位：

~~~c
CRC_XOROUT = this->XOROUT << 16;
~~~

这与当前预定义模型相匹配：所有 <code>XOROUT</code> 非零且为 16 位的模型都启用了 <code>REFOUT</code>，有效 CRC 位于高 16 位。若以后增加“16 位、<code>REFOUT</code> 关闭、<code>XOROUT</code> 非零”的自定义模型，当前对齐逻辑是否仍正确，需要单独验证，不能直接套用。

例如：

~~~text
CRC0_DR          = 0xABCD0000
模型 XOROUT      = 0xFFFF
CRC_XOROUT       = 0xFFFF0000
异或后           = 0x54320000
右移 16 位后     = 0x00005432
~~~

MODBUS 的 <code>XOROUT = 0x0000</code>，所以统一的异或语句不会改变其有效 CRC 值。

## 4. 当前工程总体 CRC 数据流

### 4.1 主要文件

- [Source/main.c](../Source/main.c)：输入数据、模型调用和结果变量。
- [lks32mc07x_crc.h](../lks32mc07x_periph_driver/Include/lks32mc07x_crc.h)：CRC 寄存器结构、模型宏、位宽宏、初始化结构体和函数声明。
- [lks32mc07x_crc.c](../lks32mc07x_periph_driver/Source/lks32mc07x_crc.c)：CRC 初始化、计算和公共模型接口。
- [lks32mc07x_sys.h](../lks32mc07x_periph_driver/Include/lks32mc07x_sys.h)：CRC0 模块时钟/复位掩码和系统函数声明。
- [lks32mc07x_sys.c](../lks32mc07x_periph_driver/Source/lks32mc07x_sys.c)：系统时钟门控和软复位实现。
- [15_CRC.md](../lks32mc07x_periph_driver/user_manual/15_CRC.md)：CRC0 寄存器和模块说明。
- [06_系统时钟复位.md](../lks32mc07x_periph_driver/user_manual/06_系统时钟复位.md)：时钟门控和模块软复位说明。
- [LK_StdPeriph.uvprojx](../LK_StdPeriph.uvprojx)：确认上述 <code>main.c</code>、CRC 驱动、SYS 驱动和启动文件参与当前 Keil target 构建。

### 4.2 数据流

~~~text
crc_data
  ↓
CRC_MODEL_xxx
  ↓
CRC_CalcCommon(CRC0, data, len, model)
  ↓
switch 选择六个模型参数
  ↓
CRC_Init(CRC0, &CRC_InitStruct)
  ↓
CRC0 时钟、模块复位、CR/POL/INIT、软件 XOROUT
  ↓
CRC_Calc(CRC0, data, len)
  ↓
逐字节写 CRC0_DR → 32 位读取 CRC0_DR → 软件 XOROUT
  ↓
REFOUT/WIDTH 对齐处理
  ↓
返回 u32 → 赋值给 u8/u16/u32 结果变量
~~~

### 4.3 从复位到 main

当前工程能从源码确认：

~~~text
Reset_Handler
  -> SystemInit()
    -> Clock_Init()
  -> ARM 运行库 __main
  -> main()
~~~

<code>main()</code> 中的通用 <code>Hardware_init()</code> 虽被注释，但 <code>SystemInit()</code> 仍由启动文件在 <code>main()</code> 前调用。<code>__main</code> 由 ARM 运行库提供，不在当前工作区；其内部每一步不能写成已由本工程源码确认。

<code>main.c</code> 中“CRC不需要初始化，可以直接使用”的注释，是指没有调用通用 <code>Hardware_init()</code>；它不表示 CRC0 完全不配置。每次 <code>CRC_CalcCommon()</code> 仍会通过 <code>CRC_Init()</code> 使能时钟、执行复位并配置 CRC 参数。

## 5. CRC_CalcCommon() 详解

### 5.1 阶段一：模型选择

函数声明为：

~~~c
u32 CRC_CalcCommon(CRC_TypeDef *CRCx,
                   u8 *data,
                   u32 len,
                   u16 CRC_MODEL_x);
~~~

四个参数依次表示：

1. CRC 外设实例；当前调用传入 <code>CRC0</code>。
2. 输入数据首地址。
3. 输入长度，单位是字节。
4. CRC 模型选择值。

<code>CRC_MODEL_CRC_16_MODBU</code> 的宏值 <code>7</code> 只用于选择 <code>switch</code> 分支。数字 7 不会直接写入 CRC 寄存器。

注意当前工程宏名实际为 <code>CRC_MODEL_CRC_16_MODBU</code>，末尾没有字母 <code>S</code>。

### 5.2 阶段二：填写参数结构体

每个有效分支都完整填写：

~~~text
WIDTH, POLY, INIT, XOROUT, REFIN, REFOUT
~~~

然后在该分支中调用 <code>CRC_Init()</code>。

当前 <code>CRC_CalcCommon()</code> 声明局部结构体后没有先调用 <code>CRC_StructInit()</code>。因此每个分支必须完整赋值；漏掉任何成员都会使用不确定值。

### 5.3 阶段三：CRC_Init

<code>CRC_Init()</code> 的实际顺序是：

1. 必要时把实际位数转换成 <code>CRC_WIDTH_x</code> 编码。
2. 调用 <code>CRC_Enable(CRCx)</code>。
3. 调用 <code>SYS_SoftResetModule(SYS_Module_CRC0)</code>。
4. 配置 <code>CRC0_CR</code> 中的 <code>REFOUT/REFIN/WIDTH</code>。
5. 执行 <code>CRC0_CR |= BIT0</code>，重置 CRC 计算状态。
6. 写入 <code>CRC0_POL</code>。
7. 写入 <code>CRC0_INIT</code>。
8. 保存软件变量 <code>CRC_XOROUT</code>。

这里有两个不同层次的“复位”：

- <code>SYS_SoftResetModule()</code>：系统级 CRC0 数字模块软复位。
- <code>CRC0_CR.RESET</code>：CRC 计算状态复位，使新数据从 <code>CRC0_INIT</code> 开始。

二者不能互相替代。

### 5.4 阶段四：CRC_Calc

数据循环为：

~~~c
while ((len--) != 0)
{
    REG8(&CRCx->DR) = *data;
    data++;
}
~~~

当数据为 <code>{1,2,3,4,5}</code>、长度为 5 时：

| 循环 | 写入值 | 写后指针 |
|---:|---:|---|
| 1 | 1 | 指向 2 |
| 2 | 2 | 指向 3 |
| 3 | 3 | 指向 4 |
| 4 | 4 | 指向 5 |
| 5 | 5 | 指向数组末尾之后 |

每次用 8 位访问写 <code>CRC0_DR</code>，写操作会触发一次 CRC 计算；硬件在前一个中间状态上继续累计。

全部数据写完后：

~~~c
val = REG32(&CRCx->DR) ^ CRC_XOROUT;
~~~

即 32 位读取结果，再执行软件 <code>XOROUT</code>。

### 5.5 阶段五：结果对齐

若 <code>REFOUT</code> 使能：

- 8 位模型：<code>val &gt;&gt;= 24</code>。
- 16 位模型：<code>val &gt;&gt;= 16</code>。
- 32 位模型：有效结果占满 32 位，不需要右移。

例如：

~~~text
0xABCD0000 >> 16 = 0x0000ABCD
~~~

### 5.6 阶段六：返回与窄化赋值

<code>CRC_CalcCommon()</code> 返回 <code>u32</code>，但 <code>main.c</code> 中按模型宽度分别使用：

- <code>u8</code> 保存 8 位 CRC；
- <code>u16</code> 保存 16 位 CRC；
- <code>u32</code> 保存 32 位 CRC。

从 <code>u32</code> 赋值给 <code>u8/u16</code> 时，只保留低 8/16 位。因此右移对齐非常重要。若 8 位有效值仍为 <code>0xAB000000</code>，直接赋值给 <code>u8</code> 得到的是 <code>0x00</code>，有效高字节会被截断。

### 5.7 当前实现的边界行为

**空数据**

<code>CRC_Calc()</code> 在 <code>len == 0</code> 时直接返回 0：

- 不写 <code>CRC0_DR</code>；
- 不读 <code>CRC0_DR</code>；
- 不应用 <code>CRC_XOROUT</code>。

**非法模型**

<code>CRC_CalcCommon()</code> 的 <code>switch</code> 没有 <code>default</code>：

- 非法模型不会调用 <code>CRC_Init()</code>；
- CRC0 可能保留之前的硬件配置；
- <code>CRC_InitStruct</code> 未初始化；
- 后面仍会调用 <code>CRC_Calc()</code>，并读取不确定的 <code>REFOUT/WIDTH</code>。

因此非法模型的行为不可靠。

**空指针和越界**

当前函数没有检查：

- <code>data == NULL</code> 且 <code>len &gt; 0</code>；
- <code>len</code> 是否超过真实缓冲区；
- <code>CRCx</code> 是否为受支持的 <code>CRC0</code>。

解引用空指针或越界指针属于未定义行为，可能读取错误数据，也可能触发异常。

## 6. CRC 硬件外设

### 6.1 CRC0 是什么

CRC0 是当前芯片的硬件 CRC 计算外设。手册给出的基地址是 <code>0x4001_0F00</code>。

| 寄存器 | 偏移 | 作用 | 当前驱动访问 |
|---|---:|---|---|
| <code>CRC0_DR</code> | <code>0x00</code> | 输入数据/读取结果 | 8 位写、32 位读 |
| <code>CRC0_CR</code> | <code>0x04</code> | 反转、位宽、计算状态复位 | 32 位配置 |
| <code>CRC0_INIT</code> | <code>0x08</code> | 初始值 | 写 |
| <code>CRC0_POL</code> | <code>0x0C</code> | 生成多项式 | 写 |

<code>CRC0_DR</code> 同时承担输入和输出：

- 写：送入待计算数据，并触发 CRC 运算。
- 读：取得当前 CRC 结果。

当前手册列出的 CRC0 寄存器中没有单独的“状态寄存器”；计算结果仍从 <code>CRC0_DR</code> 读取。

### 6.2 CRCx 参数与当前实例限制

<code>CRC_Init()</code> 虽然接收 <code>CRC_TypeDef *CRCx</code>，但配置阶段实际固定写：

~~~c
CRC0_CR
CRC0_POL
CRC0_INIT
~~~

<code>CRC_Enable()</code> 也只在 <code>CRCx == CRC0</code> 时使能时钟。只有 <code>CRC_Calc()</code> 的数据寄存器访问使用 <code>CRCx->DR</code>。

这意味着当前驱动实际面向 <code>CRC0</code>，不能仅因为函数带有 <code>CRCx</code> 参数，就认为它能安全切换到任意 CRC 实例。

### 6.3 时钟使能

<code>CRC_Enable(CRC0)</code> 最终调用：

~~~c
SYS_ModuleClockCmd(SYS_Module_CRC0, ENABLE);
~~~

其中：

~~~c
#define SYS_Module_CRC0 BIT16
~~~

系统函数执行：

~~~c
SYS->WR_PROTECT = 0x7A83;
SYS->CLK_FEN   |= BIT16;
SYS->WR_PROTECT = 0x0;
~~~

即先解除系统寄存器写保护，设置 <code>SYS->CLK_FEN</code> 的 CRC0 时钟位，再恢复写保护。

重复调用 <code>CRC_Enable()</code> 只会再次设置时钟位，不会自动复位 CRC0，也不会清除上一次计算状态。

### 6.4 时钟关闭

<code>CRC_Disable(CRC0)</code> 最终执行相当于：

~~~c
SYS->CLK_FEN &= ~BIT16;
~~~

当前 <code>main()</code> 计算完成后没有调用 <code>CRC_Disable()</code>，所以 CRC0 时钟保持使能。它不会使已经算出的 RAM 结果自动出错或消失，但可能产生额外功耗；具体功耗影响没有在当前工程中测量。

### 6.5 两种复位必须区分

#### 系统级模块软复位

当前源码：

~~~c
void SYS_SoftResetModule(uint32_t nModule)
{
    SYS->WR_PROTECT = 0x7A83;
    SYS->SFT_RST    = nModule;
    SYS->WR_PROTECT = 1;
}
~~~

#### CRC 计算状态复位

当前源码：

~~~c
CRC0_CR |= BIT0;
~~~

手册说明该位用于清除前一次 CRC 计算状态，使下一次从 <code>CRC0_INIT</code> 开始，并且该位读回恒为 0。

#### 尚未解决的源码/手册不一致

手册说明 <code>SYS_SFT_RST.CRC0_SFT_RST</code>：

- 1：复位 CRC0；
- 0：释放 CRC0。

但当前 <code>SYS_SoftResetModule()</code> 写入 <code>nModule</code> 后，没有显式把对应位清零。仅凭当前源码和 Markdown 手册，无法确认：

- 该位是否会由真实硬件自动清零；
- 当前驱动是否缺少释放复位步骤；
- 示例是否会因此在真实芯片上失败。

要下结论，需要厂商正式资料、勘误说明，或在真实芯片上读取 <code>SYS->SFT_RST</code> 并运行 CRC 测试。<code>CRC0_CR.RESET</code> 不能替代或释放 <code>SYS->SFT_RST</code>。

### 6.6 为什么可以重复配置模型

CRC0 是一个可编程外设。只要按正确顺序：

1. 保持时钟使能；
2. 重置独立报文的计算状态；
3. 写入新模型的 <code>CR/POL/INIT</code>；
4. 更新软件 <code>CRC_XOROUT</code>；
5. 再写入数据；

同一个 CRC0 就可以依次计算 CRC-8、CRC-16、CRC-32 等模型。

### 6.7 独立报文与分块报文

**两条独立报文**

即使模型相同，也必须重新建立初始状态。否则第二条报文会接着第一条报文的中间状态继续累计。

**同一报文分成两块**

若希望第二块接着第一块继续累计，则两块之间不能复位，也不能重写 <code>INIT</code>。可以初始化一次，再连续调用底层 <code>CRC_Calc()</code>；中间返回值不应被当作新一条报文的最终状态写回硬件。

每次调用 <code>CRC_CalcCommon()</code> 都会重新调用 <code>CRC_Init()</code>，因此它适合独立计算，不直接适合同一报文的跨调用连续累计。

### 6.8 中断并发与共享外设

CRC0、其内部累计状态以及文件级静态变量 <code>CRC_XOROUT</code> 都是共享资源。

若主程序配置 MODBUS 并开始计算，中断又把 CRC0 配置成 CRC-8：

- 主程序恢复后会在 CRC-8 配置上继续写数据；
- 前一中间状态已被破坏；
- <code>CRC_XOROUT</code> 也可能被中断覆盖；
- 最终结果不可靠。

可靠方案是串行化访问，例如：

- 用临界区同时保护 <code>CRC_Init()</code> 和 <code>CRC_Calc()</code>；
- 或让中断只提交 CRC 任务，由主程序统一执行。

只保护 <code>CRC_Calc()</code> 不够，因为中断也可能在初始化与计算之间改写配置。

保存/恢复寄存器并不一定可靠：CRC 的全部内部累计状态未必可完整访问，而且写 <code>CRC0_DR</code> 会触发新计算。

### 6.9 volatile 能解决什么

硬件寄存器访问通常需要 <code>volatile</code> 语义，使编译器实际执行每次读写，避免把寄存器值长期缓存或删除看似无用的写操作。

但 <code>volatile</code> 不提供：

- 原子性；
- 互斥；
- 临界区；
- 主程序与中断之间的执行顺序保证；
- CRC 配置和内部状态的保存恢复。

把 <code>crc16_MODBUS_answer</code> 声明为 <code>volatile</code>，也不能解决 CRC0 被中断重新配置的问题。

当前 <code>CRC_TypeDef</code> 成员使用 <code>__IO</code>，<code>REG8/REG32</code> 的实际宏定义最可能来自 Device Pack 提供的 <code>lks32mc07x.h</code>。该基础头文件不在当前工作区，所以不能仅凭习惯断言这些宏内部的具体写法。

## 7. 以 CRC-16/MODBUS 为完整案例

### 7.1 输入数据

~~~c
u8 crc_data[5] = {1, 2, 3, 4, 5};
~~~

<code>crc_data</code> 是完整数组，元素类型为 <code>u8</code>，每个元素占 1 字节：

~~~text
sizeof(crc_data) = 5 字节
~~~

### 7.2 调用

~~~c
crc16_MODBUS_answer =
    CRC_CalcCommon(CRC0,
                   crc_data,
                   sizeof(crc_data),
                   CRC_MODEL_CRC_16_MODBU);
~~~

四个实参依次为：

1. <code>CRC0</code>；
2. 数组首元素地址；
3. 5 字节；
4. MODBUS 模型选择值。

### 7.3 模型参数

MODBUS 分支填写：

| 参数 | 值 |
|---|---:|
| <code>WIDTH</code> | <code>CRC_WIDTH_16</code>，编码 1 |
| <code>POLY</code> | <code>0x8005</code> |
| <code>INIT</code> | <code>0xFFFF</code> |
| <code>XOROUT</code> | <code>0x0000</code> |
| <code>REFIN</code> | <code>ENABLE</code> |
| <code>REFOUT</code> | <code>ENABLE</code> |

### 7.4 配置 CRC0_CR

~~~c
CRC0_CR = (REFOUT << 12) |
          (REFIN  << 8)  |
          (WIDTH  << 4);
~~~

代入三个编码值 1：

~~~text
(1 << 12) | (1 << 8) | (1 << 4) = 0x1110
~~~

随后 CPU 写入：

~~~c
CRC0_CR |= BIT0;
~~~

写入值包含 <code>0x1111</code>，其中 <code>BIT0</code> 触发 CRC 计算状态复位。手册说明 <code>RESET</code> 位读回恒为 0，因此不能认为寄存器会一直保持为 <code>0x1111</code>。

### 7.5 配置多项式、初值和 XOROUT

~~~c
CRC0_POL  = 0x8005;
CRC0_INIT = 0xFFFF;
CRC_XOROUT = 0x0000 << 16; /* 仍为 0 */
~~~

<code>INIT</code> 放在计算状态复位后写入，避免被复位值 <code>0xFFFFFFFF</code> 覆盖。

### 7.6 逐字节输入

循环执行 5 次，按顺序写：

~~~text
1 → 2 → 3 → 4 → 5
~~~

实际语句：

~~~c
REG8(&CRCx->DR) = *data;
data++;
~~~

写 <code>CRC0_DR</code> 触发硬件 CRC 计算。每个字节都在上一个字节留下的中间状态上继续累计。

### 7.7 读取与后处理

~~~c
val = REG32(&CRCx->DR) ^ CRC_XOROUT;
~~~

MODBUS 的 <code>XOROUT</code> 为 0，所以该步骤不改变有效 CRC。

因为 <code>REFOUT = ENABLE</code> 且 <code>WIDTH = CRC_WIDTH_16</code>：

~~~c
val >>= 16;
~~~

最终 <code>CRC_CalcCommon()</code> 返回右对齐的 16 位有效值，并赋给：

~~~c
u16 crc16_MODBUS_answer;
~~~

独立软件参考算法对字节流 <code>01 02 03 04 05</code>、MODBUS 参数计算得到 <code>0xBB2A</code>。这是软件参考值；当前尚未烧录并读取真实 MCU 上的 <code>crc16_MODBUS_answer</code>，因此不能据此声明硬件验证通过。

## 8. 不同 CRC 模型为什么可以共用 CRC_CalcCommon()

### 8.1 相同的是计算框架

这些模型共用同一套流程：

~~~text
选择参数
→ 初始化 CRC0
→ 按顺序输入字节
→ 读取余数
→ XOROUT
→ 输出对齐
~~~

### 8.2 不同的是模型参数

当前头文件定义的模型如下：

| 模型宏 | WIDTH | POLY | INIT | XOROUT | REFIN | REFOUT |
|---|---:|---:|---:|---:|---|---|
| <code>CRC_MODEL_CRC_8</code> | 8 | <code>0x07</code> | <code>0x00</code> | <code>0x00</code> | false | false |
| <code>CRC_MODEL_CRC_8_ITU</code> | 8 | <code>0x07</code> | <code>0x00</code> | <code>0x55</code> | false | false |
| <code>CRC_MODEL_CRC_8_ROHC</code> | 8 | <code>0x07</code> | <code>0xFF</code> | <code>0x00</code> | true | true |
| <code>CRC_MODEL_CRC_8_MAXIMx</code> | 8 | <code>0x31</code> | <code>0x00</code> | <code>0x00</code> | true | true |
| <code>CRC_MODEL_CRC_16_IBMx1</code> | 16 | <code>0x8005</code> | <code>0x0000</code> | <code>0x0000</code> | true | true |
| <code>CRC_MODEL_CRC_16_MAXIM</code> | 16 | <code>0x8005</code> | <code>0x0000</code> | <code>0xFFFF</code> | true | true |
| <code>CRC_MODEL_CRC_16_USBx1</code> | 16 | <code>0x8005</code> | <code>0xFFFF</code> | <code>0xFFFF</code> | true | true |
| <code>CRC_MODEL_CRC_16_MODBU</code> | 16 | <code>0x8005</code> | <code>0xFFFF</code> | <code>0x0000</code> | true | true |
| <code>CRC_MODEL_CRC_16_CCITT</code> | 16 | <code>0x1021</code> | <code>0x0000</code> | <code>0x0000</code> | true | true |
| <code>CRC_MODEL_CRC_16_CCITT_FALSE</code> | 16 | <code>0x1021</code> | <code>0xFFFF</code> | <code>0x0000</code> | false | false |
| <code>CRC_MODEL_CRC_16_X25</code> | 16 | <code>0x1021</code> | <code>0xFFFF</code> | <code>0xFFFF</code> | true | true |
| <code>CRC_MODEL_CRC_16_XMODEM</code> | 16 | <code>0x1021</code> | <code>0x0000</code> | <code>0x0000</code> | false | false |
| <code>CRC_MODEL_CRC_16_DNP</code> | 16 | <code>0x3D65</code> | <code>0x0000</code> | <code>0xFFFF</code> | true | true |
| <code>CRC_MODEL_CRC_32</code> | 32 | <code>0x04C11DB7</code> | <code>0xFFFFFFFF</code> | <code>0xFFFFFFFF</code> | true | true |
| <code>CRC_MODEL_CRC_32_MPEG_2</code> | 32 | <code>0x04C11DB7</code> | <code>0xFFFFFFFF</code> | <code>0x00000000</code> | false | false |

例如：

- CRC-16/MODBUS 与 CRC-16/MAXIM 使用相同 <code>POLY = 0x8005</code>，但 <code>INIT/XOROUT</code> 不同。
- CRC-16/CCITT 与 CRC-16/CCITT-FALSE 使用相同 <code>POLY = 0x1021</code>，但 <code>INIT/REFIN/REFOUT</code> 不同。
- CRC-32 与 CRC-32/MPEG-2 使用相同位宽、多项式和初值，但 <code>XOROUT/REFIN/REFOUT</code> 不同。

因此，“算法框架基本相同，模型参数不同”的准确含义是：数据输入和移位/XOR 的硬件流程可以复用，但必须为每个模型重新提供完整参数，并正确处理输入位序和输出对齐。

## 9. 本次涉及的 C 语言与 MCU 知识

### 9.1 sizeof 是运算符

<code>sizeof</code> 不是函数，也不是通过数组首地址自动推导长度。

在 <code>main()</code> 中，<code>crc_data</code> 仍是完整类型 <code>u8[5]</code>：

~~~c
sizeof(crc_data) == 5
~~~

因为 5 个 <code>u8</code> 元素每个占 1 字节。

若定义：

~~~c
u16 data16[5];
~~~

则：

~~~c
sizeof(data16) == 10
sizeof(data16[0]) == 2
sizeof(data16) / sizeof(data16[0]) == 5
~~~

### 9.2 数组传参会调整为指针

进入：

~~~c
u32 CRC_Calc(CRC_TypeDef *CRCx, u8 *data, u32 len);
~~~

后，<code>data</code> 是指针，不再是完整数组。<code>sizeof(data)</code> 得到指针自身大小，不能得到原数组长度。这个规则与函数是否跨文件无关。

函数形参：

~~~c
void f(u32 data32[6]);
~~~

在函数类型中等价于：

~~~c
void f(u32 *data32);
~~~

形参中的 <code>[6]</code> 不会让函数保留完整数组类型，也不会自动执行边界检查。

### 9.3 下标和边界

<code>u32 data32[6]</code> 的合法下标是 <code>0～5</code>。<code>data32[6]</code> 表示第 7 个元素，已经越界。

同理，若 <code>crc_data</code> 只有 5 字节，却传入 <code>len = 6</code>，CRC 外设不会知道数组实际大小；软件会在第 6 次循环越界读取。

### 9.4 len 的单位是字节

当前 <code>CRC_Calc()</code> 每次通过 <code>REG8</code> 写一个字节，所以 <code>len</code> 是字节数，不是位数，也不自动等于任意数组的元素个数。

### 9.5 小端与序列化

本 MCU 是小端。若：

~~~c
u16 data16[2] = {0x1234, 0xABCD};
~~~

把它按 <code>u8 *</code> 读取，内存字节顺序是：

~~~text
0x34, 0x12, 0xCD, 0xAB
~~~

若协议要求 CRC 输入字节流为：

~~~text
0x12, 0x34, 0xAB, 0xCD
~~~

就应先按协议顺序序列化成 <code>u8</code> 数组，不能依赖强制转换。<code>REFIN</code> 只反转字节内部的位，不能交换高低字节。

### 9.6 宏值与硬件参数

模型宏如：

~~~c
#define CRC_MODEL_CRC_16_MODBU 7
~~~

只是 <code>switch</code> 选择值。真正写硬件的是该分支设置的六个参数。

<code>CRC_WIDTH_16</code> 的值为 1，是寄存器编码，不表示“1 位 CRC”。

### 9.7 switch-case 与默认分支

模型选择 <code>switch</code> 应处理非法值。只先调用 <code>CRC_StructInit()</code> 不能代替模型合法性检查，否则非法模型可能被静默当成默认 CRC-8，隐藏调用错误。

### 9.8 结构体初始化

<code>CRC_StructInit()</code> 的默认参数为：

~~~text
POLY   = 0x07
INIT   = 0
XOROUT = 0
REFIN  = DISABLE
REFOUT = DISABLE
WIDTH  = CRC_WIDTH_8
~~~

它能让成员先具有确定值，但当前 <code>CRC_CalcCommon()</code> 没有调用它。

### 9.9 const 指针

当前 <code>CRC_Calc()</code> 只读取输入数据，因此更严格的接口可以使用：

~~~c
const u8 *data
~~~

它表示“指向只读数据的指针”：

- 不能通过 <code>data</code> 修改所指数据；
- 指针变量本身仍能执行 <code>data++</code>；
- 它不是静态变量；
- 它不是“常量指针”。

对比：

~~~c
u8 * const data
~~~

表示指针自身不能改，但所指数据可改，不适合当前需要 <code>data++</code> 的循环。

这是接口改进思路，当前源码尚未修改。

### 9.10 返回值与错误状态

合法 CRC 可能等于 <code>0</code> 或 <code>0xFFFFFFFF</code>，所以不能可靠地拿某个 CRC 数值本身当通用错误码。

更稳妥的设计是：

- 函数返回成功/失败状态；
- 通过 <code>u32 *answer</code> 输出 CRC；
- 入口检查 <code>answer != NULL</code>；
- 失败时不解引用、不写入 <code>*answer</code>。

普通 C 代码可以检查空指针，但不能通用地判断任意非空指针是否为野指针，除非系统另有合法地址范围和对齐约束。

### 9.11 临界区

保护共享 CRC0 时，临界区必须覆盖完整的“初始化 + 计算”，不能只包住数据循环。否则中断仍可能在两阶段之间改写寄存器和 <code>CRC_XOROUT</code>。

## 10. 容易混淆的概念

> **错误理解：** <code>sizeof(crc_data)</code> 把数组首地址传给一个函数，再自动计算数组长度。  
> **正确理解：** <code>sizeof</code> 是运算符；在数组仍保持完整类型的作用域中，它得到整个数组占用的字节数。  
> **原因：** 数组传入函数后会调整为指针，函数内的 <code>sizeof(data)</code> 只能得到指针大小。

> **错误理解：** <code>u16 data16[5]</code> 的 <code>sizeof</code> 是 5。  
> **正确理解：** 总大小是 10 字节，元素个数是 <code>sizeof(data16) / sizeof(data16[0])</code>。  
> **原因：** <code>sizeof</code> 的单位是字节，不是元素个数。

> **错误理解：** <code>^</code> 表示按位与。  
> **正确理解：** <code>^</code> 是按位异或，<code>&</code> 才是按位与。  
> **原因：** <code>XOROUT</code> 必须用 XOR 应用到结果。

> **错误理解：** <code>WIDTH</code> 和 <code>CRC_XOROUT</code> 都是硬件寄存器。  
> **正确理解：** <code>WIDTH</code> 是结构体字段，写入 <code>CRC0_CR[5:4]</code>；<code>CRC_XOROUT</code> 是驱动中的文件级静态软件变量。  
> **原因：** 真正的主要硬件寄存器是 <code>CRC0_CR/POL/INIT/DR</code>。

> **错误理解：** <code>CRC_MODEL_CRC_16_MODBU</code> 的数值 7 会写进硬件。  
> **正确理解：** 7 只选择 <code>switch</code> 分支，分支中的六个参数才配置硬件和软件状态。  
> **原因：** 模型宏是软件选择标识，不是寄存器字段。

> **错误理解：** <code>REFIN</code> 会交换数组中的字节顺序。  
> **正确理解：** 当前 <code>REFIN = ENABLE</code> 表示反转每个字节内部的位；字节顺序不变。  
> **原因：** <code>0x01</code> 变成 <code>0x80</code>，但它仍是数据流中的第一个字节。

> **错误理解：** 小端的 <code>u16 0x1234</code> 在内存中先是 <code>0x12</code>。  
> **正确理解：** 小端先存低字节 <code>0x34</code>，后存 <code>0x12</code>。  
> **原因：** CRC 输入必须按协议字节流准备，不能用 <code>REFIN</code> 修正端序。

> **错误理解：** <code>0xABCD0000 &gt;&gt; 16</code> 是某个重新计算出的 CRC。  
> **正确理解：** 结果是 <code>0x0000ABCD</code>，只是把原高 16 位移动到低 16 位。  
> **原因：** 右移用于返回值对齐，不执行新的 CRC 算法。

> **错误理解：** 16 位 <code>XOROUT</code> 直接放低 16 位也一样。  
> **正确理解：** 当前驱动在右移前异或；有效 CRC 位于高 16 位，所以 <code>XOROUT</code> 先左移 16 位。  
> **原因：** 若异或低 16 位，掩码不会作用到有效结果，随后还会被右移丢弃。

> **错误理解：** <code>WIDTH = 2</code> 表示 2 位 CRC，或因为不进 <code>switch</code> 所以寄存器保持默认 0。  
> **正确理解：** 2 是 <code>CRC_WIDTH_8</code> 的寄存器编码，仍会通过 <code>2 &lt;&lt; 4</code> 写入 <code>CRC0_CR[5:4] = 10b</code>。  
> **原因：** 0～3 被直接当作硬件编码。

> **错误理解：** <code>const u8 *data</code> 是静态常量，并用于阻止编译器优化。  
> **正确理解：** 它是“指向只读数据的可变指针”，用于禁止通过该指针修改输入。  
> **原因：** <code>const</code> 修饰所指对象，指针本身仍可递增。

> **错误理解：** <code>volatile</code> 能保证主程序和中断同时使用 CRC0 时数据正确。  
> **正确理解：** <code>volatile</code> 只约束编译器访问，不能提供互斥、原子性或临界区。  
> **原因：** 中断仍能在运行时改写共享寄存器、内部状态和 <code>CRC_XOROUT</code>。

> **错误理解：** <code>SYS_SoftResetModule()</code> 与 <code>CRC0_CR |= BIT0</code> 是同一种复位。  
> **正确理解：** 前者是系统级模块复位，后者是 CRC 计算状态复位。  
> **原因：** 它们操作不同寄存器，作用对象和目的不同。

> **错误理解：** 设置 <code>CRC0_CR.RESET</code> 可以释放 <code>SYS->SFT_RST</code>。  
> **正确理解：** 两者互不替代。  
> **原因：** 当前源码/手册对系统软复位释放还存在未确认的不一致，必须通过正式资料或硬件验证。

> **错误理解：** <code>val = DR ^ CRC_XOROUT</code> 之后，再把结果赋给 <code>CRC_XOROUT</code>。  
> **正确理解：** 异或结果保存到局部变量 <code>val</code>；<code>CRC_XOROUT</code> 是输入掩码。  
> **原因：** <code>val</code> 后续还要右移、返回并赋给 <code>*_answer</code>。

> **错误理解：** 非法模型可以安全地退回默认 CRC-8。  
> **正确理解：** 当前代码没有默认初始化，非法模型会产生不确定行为；即使先填默认值，静默退回 CRC-8 也会隐藏调用错误。  
> **原因：** 应明确返回错误状态，而不是返回一个看似合法的 CRC。

> **错误理解：** 空指针有一个“空内容”，可以写入 CRC0_DR。  
> **正确理解：** 解引用空指针属于未定义行为。  
> **原因：** 可能读到错误地址，也可能触发异常，不能依赖固定表现。

> **错误理解：** PC 软件参考值正确，就证明 MCU 硬件已经通过验证。  
> **正确理解：** 软件参考值只确认算法参数和期望值；真实硬件还需编译、烧录、运行并读取变量。  
> **原因：** 软件参考不能证明时钟、复位和寄存器访问正确。

> **错误理解：** CRC0 时钟一直使能会让已计算结果变错。  
> **正确理解：** 已保存到 RAM 的结果不会因外设时钟保持使能而自动改变。  
> **原因：** 主要关注点是功耗和资源状态，不是已完成结果被自动重算。

## 11. CRC 工程知识地图

### 11.1 学习主线

当前对 CRC 的理解已经可以归纳为三条并行主线：

- **理论主线**：理解 CRC 的目的、模 2 运算和六个模型参数。
- **软件主线**：理解模型宏、<code>CRC_CalcCommon()</code>、<code>CRC_Init()</code> 和 <code>CRC_Calc()</code> 怎样组织计算流程。
- **硬件主线**：理解 CRC0 的时钟、复位、配置寄存器、数据寄存器和内部累计状态。

三条主线最终在 CRC-16/MODBUS 案例中汇合，再用边界条件、并发访问和源码/手册不一致进行故障分析：

~~~mermaid
flowchart TD
    A[CRC]
    B[理论]
    C[软件实现]
    D[硬件实现]
    E[六个模型参数]
    F[CRC_CalcCommon]
    G[CRC0]
    H[CRC-16/MODBUS 完整案例]
    I[故障分析]

    A --> B
    A --> C
    A --> D
    B --> E
    C --> F
    D --> G
    E --> H
    F --> H
    G --> H
    H --> I
~~~

这不是三套互相独立的知识：

- 六个参数是理论模型的定义，也是软件结构体和硬件配置的依据。
- <code>CRC_CalcCommon()</code> 是模型参数进入驱动流程的软件入口。
- CRC0 是实际执行逐字节累计计算的硬件。
- MODBUS 案例用于把参数、代码和寄存器串成一条完整路径。
- 故障分析用于检查这条路径在哪一层可能失效。

### 11.2 参数到结果的实现映射

~~~mermaid
flowchart TD
    A[CRC 理论模型<br/>WIDTH / POLY / INIT / REFIN / REFOUT / XOROUT]
    B[模型宏 CRC_MODEL_xxx]
    C[CRC_CalcCommon<br/>switch 选择参数]
    D[CRC_InitTypeDef]
    E[CRC_Init]
    F[CRC0 时钟与模块复位]
    G[CRC0_CR<br/>WIDTH / REFIN / REFOUT / RESET]
    H[CRC0_POL]
    I[CRC0_INIT]
    J[软件变量 CRC_XOROUT]
    K[CRC_Calc]
    L[8 位写 CRC0_DR<br/>每次写入触发计算]
    M[32 位读 CRC0_DR]
    N[XOROUT 与 REFOUT/WIDTH 对齐]
    O[返回 u32]
    P[u8 / u16 / u32 answer]

    A --> B
    B --> C
    C --> D
    D --> E
    E --> F
    E --> G
    E --> H
    E --> I
    E --> J
    E --> K
    K --> L
    L --> M
    M --> N
    J --> N
    N --> O
    O --> P
~~~

## 12. 当前掌握程度

### 已经理解

根据问答表现，已经表现出基本掌握：

- 能把 CRC 知识分成理论、软件实现和硬件实现三层，并用 MODBUS 案例把三层连接起来。
- <code>crc_data</code> 是待计算 CRC 的输入字节数组。
- <code>CRC_MODEL_xxx</code> 用于选择模型分支，不直接写硬件。
- <code>CRC_CalcCommon()</code> 四个参数的基本含义。
- MODBUS 的六个参数及其主要映射关系。
- <code>CRC0_CR/POL/INIT/DR</code> 的主要作用。
- 数据通过 <code>REG8(&CRCx->DR) = *data</code> 逐字节进入 CRC0。
- 写 <code>CRC0_DR</code> 触发计算，读 <code>CRC0_DR</code> 取得结果。
- <code>^</code> 是 XOR，结果由 <code>val</code> 返回。
- 独立报文要重新初始化；同一报文分块累计时不能在块之间复位。
- 主程序与中断共享 CRC0 会互相破坏，临界区要覆盖初始化和计算。
- 当前示例只计算 CRC，没有执行通过/失败比较。
- 真实硬件验证需要编译、烧录、运行和读取结果。

### 基本理解但需要复习

问答中曾出现混淆或回答不稳定，建议重点复习：

- <code>sizeof</code> 数组、元素大小、元素个数公式，以及数组传参后的指针退化。
- <code>CRC_WIDTH_x</code> 的 0/1/2/3 是寄存器编码，不是实际位数。
- <code>REFOUT</code> 后 8/16 位结果为何位于高位，以及右移对齐。
- 16 位 <code>XOROUT</code> 为什么先左移 16 位。
- 小端内存中的多字节数据顺序，以及协议序列化。
- <code>REFIN</code> 只反转字节内部的位，不交换字节顺序。
- <code>volatile</code> 的能力边界。
- <code>const u8 *data</code> 与 <code>u8 * const data</code> 的区别。
- 空指针、越界和非法模型的实际风险。
- 系统级模块复位与 CRC 计算状态复位的区别。
- 完整结果链：读 <code>DR</code> → XOROUT → 右移对齐 → 返回 → 窄化赋值。
- 在不查看笔记时，按“六参数 → 结构体 → 寄存器 → 数据输入 → 结果后处理”完整复述一次调用链。

### 尚未深入

当前尚未展开或没有完成验证：

- 手工推导较长数据的模 2 除法全过程。
- 不同生成多项式对具体错误模式的检出能力证明。
- 7 位 CRC 的公共模型支持与结果对齐。
- 为驱动设计并实现完整的参数校验、状态返回和可重入接口。
- <code>REG8/REG32/__IO</code> 在 Device Pack 基础头文件中的确切定义。
- <code>SYS_SoftResetModule()</code> 是否需要显式释放复位的硬件结论。
- ARM 运行库 <code>__main</code> 的内部实现。
- 使用 ARMCC 5 实际编译本工程。
- 在 <code>LKS32MC071CBT8</code> 目标板上验证所有模型和边界条件。
- 对空输入、非法模型、连续切换模型和分块数据进行系统测试。

### 学习记录

### 2026-08-20
完成第一阶段 CRC 学习：
- CRC 基本目的
- CRC 六参数
- CRC_CalcCommon
- CRC_Init
- CRC_Calc
- 硬件 CRC 外设
- 中断修改 CRC 配置问题

仍需加强：
- 多项式数学原理
- REFIN/REFOUT 的严格定义
- CRC 软件算法手算过程

## 13. 自测题

### 基础概念

1. CRC 的主要目的是什么？为什么它不能替代消息认证码？
2. CRC 模型的六个参数是什么？
3. 模 2 运算中为什么经常用 XOR，而不是普通带进位加减法？
4. <code>REFIN = ENABLE</code> 是否会把 <code>{1,2,3}</code> 变成 <code>{3,2,1}</code>？<code>0x01</code> 会怎样变化？
5. <code>CRC_MODEL_CRC_16_MODBU</code> 的宏值 7 在程序中真正起什么作用？

### 看代码

6. 为什么 <code>sizeof(crc_data)</code> 是 5，而 <code>CRC_Calc()</code> 内的 <code>sizeof(data)</code> 不能得到 5？
7. <code>CRC_CalcCommon(CRC0, crc_data, sizeof(crc_data), CRC_MODEL_CRC_16_MODBU)</code> 的四个参数分别是什么？
8. <code>WIDTH/POLY/INIT/XOROUT/REFIN/REFOUT</code> 分别写到哪些硬件寄存器或软件变量？
9. <code>while ((len--) != 0)</code> 和 <code>data++</code> 如何把 5 个字节送入 CRC0？
10. 若 <code>CRC0_DR = 0xABCD0000</code>、16 位模型 <code>XOROUT = 0xFFFF</code> 且启用 <code>REFOUT</code>，驱动最终返回什么值？

### 工程分析

11. <code>CRC_Enable(CRC0)</code> 最终修改哪个系统寄存器的哪一位？
12. <code>SYS_SoftResetModule(SYS_Module_CRC0)</code> 与 <code>CRC0_CR |= BIT0</code> 有什么区别？
13. 两条独立报文连续使用同一模型时为什么仍要重置状态？同一报文分成两块时为什么反而不能在块之间重置？
14. 小端 MCU 上，<code>u16 data[2] = {0x1234, 0xABCD}</code> 按 <code>u8 *</code> 读取时，四个字节顺序是什么？
15. <code>volatile</code> 能解决什么？为什么不能解决主程序和中断同时使用 CRC0 的冲突？

### 故障分析

16. 传入未定义模型值时，当前 <code>CRC_CalcCommon()</code> 为什么不可靠？
17. <code>CRC_Calc(CRC0, NULL, 5)</code> 可能发生什么？
18. <code>crc_data</code> 只有 5 字节却传入 <code>len = 6</code>，CRC0 为什么不能自动阻止越界？
19. 主程序计算 MODBUS 时，中断把 CRC0 改成 CRC-8，会破坏哪些状态？临界区应覆盖哪些调用？
20. 源码没有显式清零 <code>SYS->SFT_RST</code>，手册却写 0 才释放复位。为什么不能仅凭这一点直接断言示例一定不能运行？下一步应怎样验证？

## 14. 自测题答案

<details>
<summary>展开答案</summary>

### 基础概念答案

1. CRC 用于检测数据的意外变化。它不具备密钥和身份认证能力，攻击者可修改数据后重新计算 CRC，因此不能替代消息认证码。
2. <code>WIDTH、POLY、INIT、REFIN、REFOUT、XOROUT</code>。
3. CRC 的多项式运算在 GF(2) 上进行，没有进位和借位，加减都可表示为按位 XOR。
4. 不会交换字节顺序；它反转每个输入字节内部的位。<code>0x01</code> 变成 <code>0x80</code>。
5. 它只用于匹配 <code>switch</code> 的 MODBUS 分支；分支填写的六个参数才进入硬件和软件配置。

### 看代码答案

6. 在 <code>main()</code> 中它是完整 <code>u8[5]</code> 数组；传入函数后形参是 <code>u8 *</code>，<code>sizeof(data)</code> 只得到指针大小。
7. CRC0 外设实例、输入首地址、输入字节数、模型选择值。
8. <code>WIDTH/REFIN/REFOUT</code> 写 <code>CRC0_CR</code>；<code>POLY</code> 写 <code>CRC0_POL</code>；<code>INIT</code> 写 <code>CRC0_INIT</code>；<code>XOROUT</code> 保存到静态软件变量 <code>CRC_XOROUT</code>。
9. <code>len--</code> 控制循环 5 次，<code>*data</code> 取得当前字节，<code>data++</code> 移到下一字节，依次写入 1、2、3、4、5。
10. <code>CRC_XOROUT = 0xFFFF0000</code>；异或得到 <code>0x54320000</code>；右移 16 位后返回 <code>0x5432</code>。

### 工程分析答案

11. 解除写保护后设置 <code>SYS->CLK_FEN</code> 的 <code>BIT16</code>，然后恢复写保护。
12. 前者是系统级 CRC0 数字模块软复位；后者清除 CRC 计算累计状态，使新计算从 <code>CRC0_INIT</code> 开始。
13. 独立报文必须从模型规定的 <code>INIT</code> 开始，否则第二条会接着第一条状态累计；同一报文分块时需要保留前一块的中间状态。
14. <code>0x34, 0x12, 0xCD, 0xAB</code>。
15. <code>volatile</code> 保证实际寄存器读写不被普通优化省略，但不提供互斥、原子性或执行顺序保护，无法阻止中断改写 CRC0。

### 故障分析答案

16. <code>switch</code> 没有 <code>default</code>，不会初始化新模型；局部 <code>CRC_InitStruct</code> 成员不确定，后面仍计算并读取 <code>REFOUT/WIDTH</code>。
17. <code>*data</code> 解引用空指针，属于未定义行为；可能读错地址或触发异常。
18. 硬件只接收软件写入的字节，不知道 C 数组边界；第 6 次循环会在软件中越界读取。
19. 会破坏 <code>CRC0_CR/POL/INIT</code>、内部累计状态和静态 <code>CRC_XOROUT</code>。临界区必须同时覆盖 <code>CRC_Init()</code> 和 <code>CRC_Calc()</code>。
20. 当前资料不能确认该位是否硬件自动清零，也不能排除文档或驱动差异。应查厂商正式资料/勘误，并在真实芯片上读取 <code>SYS->SFT_RST</code>、运行 CRC、比较独立参考值。

</details>
