# AGENTS.md

本文件适用于工程根目录及所有子目录。处理本工程时，应以实际源码、Keil 工程配置和芯片文档为依据；本文件只记录可长期复用的工程事实和工作规则。

## 1. 项目概览

- 本工程是 LKS32MC07x 系列 MCU 的 CRC0 外设示例工程，用于演示多种常见 CRC 模型的计算。
- 目标器件：`LKS32MC071CBT8`。
- CPU：ARM Cortex-M0，小端。
- Keil target：`Linko 07x Project`。
- 工程依赖 Linko Device Pack；设备基础头文件 `LKS32MC07x.h` 由 Device Pack 提供，不在本工作区内。

## 2. 目录和主要文件

- `Source/`：应用层源码。
  - `main.c`：程序入口、CRC 示例调用和结果变量。
  - `hardware_init.c`：系统时钟、系统初始化和通用硬件初始化函数。
  - `interrupt.c`：中断服务函数。
- `lks32mc07x_periph_driver/Include/`：芯片厂商标准外设驱动头文件。
- `lks32mc07x_periph_driver/Source/`：芯片厂商标准外设驱动源码和启动汇编。
- `lks32mc07x_periph_driver/user_manual/`：芯片用户手册的 Markdown 转换版本，用于辅助检索寄存器和模块说明。
- `lks32mc07x_periph_driver/hal/`：另一套 HAL 实现。是否参与目标构建必须以 Keil 工程文件为准，不得仅因文件存在就认为已编译。
- `RTE/`：Keil RTE/CMSIS 配置。
- `LK_StdPeriph.uvprojx`：Keil 主工程文件，是确认 target、源文件列表、器件和工具链配置的主要依据。
- `LK_StdPeriph.uvoptx`：Keil 用户和调试选项。
- `project_clean.bat`：工程清理脚本；未得到明确授权时不得执行。

## 3. 程序入口和启动关系

- C 入口：`Source/main.c` 中的 `int main(void)`。
- 复位入口：`lks32mc07x_periph_driver/Source/startup_lks32mc07x.s` 中的 `Reset_Handler`。
- `SystemInit()` 和 `Clock_Init()` 位于 `Source/hardware_init.c`。
- 启动主路径为：

  ```text
  Reset_Handler
    -> SystemInit()
      -> Clock_Init()
    -> ARM 运行库 __main
    -> main()
  ```

- `__main` 属于 ARM 运行库，其内部实现不在当前工作区。分析时不得把惯常行为写成已由本工程源码确认的事实。

## 4. CRC 模块

主要文件：

- `Source/main.c`：调用 CRC 公共接口。
- `lks32mc07x_periph_driver/Include/lks32mc07x_crc.h`：CRC 寄存器结构、初始化结构、模型宏、宽度宏和函数声明。
- `lks32mc07x_periph_driver/Source/lks32mc07x_crc.c`：CRC0 驱动实现。
- `lks32mc07x_periph_driver/Include/lks32mc07x_sys.h`：CRC0 模块时钟/复位相关宏和系统接口声明。
- `lks32mc07x_periph_driver/Source/lks32mc07x_sys.c`：系统模块时钟和软复位实现。
- `lks32mc07x_periph_driver/Include/lks32mc07x_user_manual.h`：CRC0 及系统寄存器位域宏。
- `lks32mc07x_periph_driver/user_manual/15_CRC.md`：CRC0 寄存器说明。
- `lks32mc07x_periph_driver/user_manual/06_系统时钟复位.md`：时钟门控和模块软复位说明。

主要函数：

- `CRC_CalcCommon()`：根据模型选择参数，初始化 CRC0，调用底层计算并处理结果对齐。
- `CRC_Init()`：配置 CRC 宽度、多项式、初始值、输入/输出反转和软件 XOROUT。
- `CRC_Calc()`：向 CRC 数据寄存器写入数据并读取计算结果。
- `CRC_StructInit()`：填写默认 CRC 初始化结构。
- `CRC_Enable()`、`CRC_Disable()`：控制 CRC0 模块时钟。
- 下层系统接口：`SYS_ModuleClockCmd()`、`SYS_SoftResetModule()`。

主要调用关系：

```text
main()
  -> CRC_CalcCommon()
    -> CRC_Init()
      -> CRC_Enable()
        -> SYS_ModuleClockCmd()
      -> SYS_SoftResetModule()
      -> 配置 CRC0_CR / CRC0_POL / CRC0_INIT
    -> CRC_Calc()
      -> 写入并读取 CRC0_DR
```

分析 CRC 模型时，必须从 `lks32mc07x_crc.h` 和 `lks32mc07x_crc.c` 核对 WIDTH、POLY、INIT、XOROUT、REFIN、REFOUT，不得只凭模型名称推断参数。

## 5. 编译环境

根据 `LK_StdPeriph.uvprojx` 可以确认：

- 工程格式：Keil µVision。
- 工具集：`ARM-ADS`。
- C 编译器配置：ARMCC 5，`V5.06 update 7 (build 960)`。
- Arm Compiler 6 未启用。
- C99 已启用。
- Device Pack：`Linko.LKS07x.1.0.5`。
- CMSIS CORE 组件：`5.5.0`；CMSIS Pack：`5.8.0`。
- 构建输出目录配置为 `Objects/`，列表目录配置为 `Listings/`。
- 工程没有配置自定义 scatter file，内存布局由 Keil target 配置提供。

当前环境是否安装可用的 Keil 命令行工具、烧录工具版本、目标板连接状态和具体构建命令，不能仅从工程文件确认。需要时先检查实际环境，不得猜测。

## 6. 代码分析规则

1. 默认先分析、后修改。
2. 用户未明确要求修改时，只执行只读分析，不修改任何工程文件。
3. 分析前先确认目录结构、Keil target 实际包含的文件、头文件关系和符号引用。
4. 分析函数时尽量给出完整调用链，包括入口、调用者、被调函数和最终硬件访问。
5. 涉及寄存器时，指出寄存器名称、关键位、访问宽度、读写方向及参数到位域的映射。
6. 区分当前 target 实际编译的代码、工作区内未参与编译的备用实现，以及 Device Pack/运行库提供的外部代码。
7. 结论尽量标注文件路径、函数名和关键代码位置。
8. 注释、手册和实现不一致时，同时说明各自内容，不擅自选择结论。
9. 无法从工程确认的信息必须明确标记为“无法确认”或“需要进一步验证”，不得猜测。
10. 纯分析任务不得执行构建、清理、格式化、代码生成、烧录或其他可能改变工程或目标硬件状态的操作。

## 7. 代码修改规则

1. 修改前先说明修改方案、目标文件、影响范围和验证计划。
2. 尽量只修改与任务直接相关的文件，保留用户已有内容和无关改动。
3. 不进行无关重构、批量格式化、全文件换行转换或命名清理。
4. 优先在应用层 `Source/` 中实现需求，不随意修改芯片厂商底层驱动库。
5. 如果根因位于厂商驱动且确需修改，先说明证据、兼容性风险和替代方案，再等待任务授权。
6. 不修改 Keil 工程配置、启动文件、链接配置、中断向量或 Device Pack 文件，除非任务明确要求。
7. 未经明确授权，不执行 `project_clean.bat`，不删除构建产物或其他文件。
8. 保持现有 C 代码风格、类型体系、命名方式和注释语言，不擅自迁移到另一套 HAL。
9. 修改寄存器代码时检查写保护、时钟门控、复位与释放顺序、访问宽度、保留位和读改写副作用。
10. 修改完成后说明修改文件、修改原因、行为变化、验证方法和未验证风险。

## 8. 验证规则

1. 验证强度应与修改风险相匹配。
2. 至少进行静态复查：调用链、声明/定义、常量和位宽、边界条件、Keil target 文件列表，以及是否误改其他文件。
3. 只有在工具链可用且任务允许生成构建产物时才执行编译；应使用工程配置的 ARMCC 5 环境。
4. 未实际编译时明确说明“未编译”，不得把静态检查描述为编译通过。
5. CRC 算法验证应核对每个模型的完整参数，并覆盖正常数据、空输入、非法参数和连续切换模型等相关边界。
6. 软件参考值只能验证算法和参数，不能证明真实芯片上的时钟、复位和寄存器访问正确。
7. 只有实际连接目标板、烧录并读取运行结果后，才能声明硬件验证通过。
8. 交付时区分“已验证”“静态推断”和“无法确认”。

## 9. AGENTS.md 自维护规则

1. 本文件只记录长期稳定、适用于后续任务的工程事实和工作规则。
2. 不写入一次性问题、临时调试结论、未经验证的推测、单次会话要求或短期环境状态。
3. 如果以后发现长期有效的新信息、规则，或本文件与工程长期结构发生不一致，应先向用户提出更新建议，说明拟修改内容和依据。
4. 只有得到用户明确确认后，才可以修改 `AGENTS.md`；不得在其他任务中自动更新。
5. 更新时只修改与已确认建议相关的章节，并在交付说明中列出变更内容。

