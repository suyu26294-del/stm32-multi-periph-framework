# STM32 多外设驱动与板级软件框架

这是一个围绕 `STM32F407` 设计的嵌入式项目示例，目标是搭建一套可复用、可扩展、可压测、可演示的板级软件框架。项目采用 `BSP + Driver + Device + Service + Simulation + Dashboard` 分层设计，既保留了真实固件工程的组织方式，也提供了主机侧仿真、故障注入、压测脚本和可视化看板，便于开发、验证和展示。

## 项目目标

- 构建适用于 `STM32F407` 的通用板级软件框架。
- 封装 `UART / I2C / SPI / Timer / GPIO / CAN` 等多类外设驱动。
- 支持 `阻塞 / 中断 / DMA` 等不同驱动工作模式。
- 集成 `MPU6050 / AT24C02 / BH1750 / SSD1306` 等设备驱动。
- 提供面向业务的服务层任务，包括采样、遥测、CLI、健康监控和显示刷新。
- 支持异常注入与恢复，验证系统的鲁棒性。
- 支持主机侧压测和本地 Web 看板展示。

## 项目结构

- `bsp/`
  板级初始化与板版本切换逻辑，包括时钟、引脚、外设资源映射等抽象。
- `drivers/`
  基础驱动层，提供统一的 `drv_status_t`、`drv_mode_t` 和各类外设句柄。
- `devices/`
  设备驱动层，将底层总线读写封装成器件语义。
- `services/`
  服务层任务，负责系统业务编排。
- `sim/`
  主机侧仿真后端，用来模拟 DMA、中断、总线异常、设备数据和恢复过程。
- `tools/bench/`
  压测脚本，自动运行多个场景并输出 `JSONL / CSV / summary.json`。
- `dashboard/`
  本地 Web 看板，展示吞吐、时延、错误、恢复和场景通过情况。
- `firmware/`
  ARM 目标入口，预留交叉编译和真实上板扩展位置。
- `docs/`
  架构说明与项目文档。

## 主要功能

### 1. BSP 层

- 支持 `board_rev_a` 与 `board_rev_b` 两套板级配置。
- 提供统一的 `board_config_t` 描述板级差异。
- 预留时钟、GPIO、USART、I2C、SPI、CAN、DMA、NVIC 的真实接入边界。

### 2. 驱动层

- `UART`
  - 支持 `blocking / irq / dma` 模式切换
  - 环形缓冲区发送
  - overrun / DMA timeout 注入与观测
- `I2C`
  - 支持设备探测
  - 支持寄存器读写
  - 支持 stuck-bus 恢复
- `SPI`
  - 支持片选管理
  - 支持全双工传输
  - 支持传输异常注入
- `CAN`
  - 支持帧发送
  - 支持 bus-off 故障注入与恢复
- `Timer / GPIO`
  - 为定时任务和中断输入提供统一接口

### 3. 设备层

- `MPU6050`
  IMU 读取加速度、陀螺仪与温度缓存。
- `AT24C02`
  EEPROM 读写与回读自检。
- `BH1750`
  光照数据读取。
- `SSD1306`
  OLED 刷新与显示演示。

### 4. 服务层

- `sensor_service`
  周期采样传感器数据。
- `telemetry_service`
  打包 UART 遥测数据，并以高频率发送 CAN 帧。
- `cli_service`
  处理调试命令。
- `health_service`
  汇总错误数、恢复数、队列深度和任务抖动。
- `display_service`
  周期刷新 OLED 状态页。

### 5. 调试与测试

- 支持命令行：
  - `help`
  - `board`
  - `uart mode <blocking|irq|dma>`
  - `i2c scan`
  - `imu read`
  - `eeprom test`
  - `light read`
  - `oled demo`
  - `can ping`
  - `health`
  - `selftest`
  - `inject fault <name> <ms>`
  - `bench status`
- 支持故障注入：
  - `i2c_nack`
  - `i2c_stuck`
  - `uart_overrun`
  - `uart_dma_timeout`
  - `spi_mismatch`
  - `can_bus_off`
  - `selftest_fail`

## 压测与指标

主机仿真链路内置压测场景，默认覆盖：

- `baseline_dma`
- `uart_irq_mode`
- `i2c_stuck_recovery`
- `can_bus_off_recovery`
- `spi_mismatch_recovery`

当前实现可在本机生成结果并输出到 `tools/results/`。最近一次验证结果达到：

- UART 峰值吞吐约 `745 kbps`
- CAN 约 `1000 fps`
- OLED 刷新约 `15 fps`
- 恢复时间约 `120 ms`
- 任务抖动 `p95 < 2 ms`

## 本地构建与运行

建议在 WSL Ubuntu 中执行。

### 构建

```bash
cd /home/lio/projects/stm32-multi-periph-framework
cmake -S . -B build-linux
cmake --build build-linux -j2
ctest --test-dir build-linux --output-on-failure
```

### 运行主机仿真

```bash
./build-linux/host_native --scenario baseline --duration-ms 5000
```

### 运行压测

```bash
python3 tools/bench/run_bench.py
```

### 启动可视化看板

```bash
python3 dashboard/server.py --host 127.0.0.1 --port 8000
```

浏览器打开：

- [http://127.0.0.1:8000](http://127.0.0.1:8000)

## ARM 真实固件扩展

项目已预留 ARM 工具链入口：

- `cmake/arm-none-eabi-toolchain.cmake`
- `firmware/main_stm32f407.c`

后续只需接入真实的 `STM32 HAL / CMSIS / FreeRTOS` 代码，即可将当前架构迁移到实际板卡编译环境。

## 适用场景

这个项目适合用于：

- 嵌入式驱动框架展示
- 校招 / 社招项目展示
- 板级软件架构练习
- 多外设协同调试演示
- 故障注入与系统鲁棒性验证

## 当前状态

- 主机侧仿真、压测、可视化、测试链路已经可运行。
- ARM 上板入口已预留，但还未纳入完整供应商 HAL 源码。
- 如果需要接入真实开发板，可在当前结构上继续扩展启动文件、链接脚本、中断向量表和 HAL 初始化代码。
