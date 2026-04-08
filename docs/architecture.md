# Architecture

## Layering

工程分成五层：

1. `BSP`
   负责板版本切换、时钟与外设映射、总线恢复入口。
2. `Drivers`
   负责 UART / I2C / SPI / Timer / GPIO / CAN 的统一抽象和错误码。
3. `Devices`
   负责把总线读写组装成具体器件行为。
4. `Services`
   负责周期采样、数据打包、CLI 命令、健康状态和 OLED 页面刷新。
5. `Simulation / Bench / Dashboard`
   负责在主机上模拟 DMA、中断、总线异常、吞吐压力和可视化展示。

## Board Profiles

- `board_rev_a`
  - CLI `115200`
  - 状态灯 `GPIOC13`
  - 按键 `GPIOA0`
- `board_rev_b`
  - CLI `921600`
  - 状态灯 `GPIOB7`
  - 按键 `GPIOC5`

两套配置共享相同驱动和服务实现，只通过 `board_config_t` 切换板级差异。

## Runtime Flow

- `sensor_service`
  - 每 `10ms` 刷新传感器缓存
- `telemetry_service`
  - 每 `10ms` 打包一帧大负载 UART DMA 数据
  - 每周期发送 `10` 帧 CAN，形成 `1000 fps`
- `health_service`
  - 每 `50ms` 汇总错误数、恢复数、队列深度、抖动
- `display_service`
  - 每 `66ms` 刷新 OLED，约 `15 fps`

## Fault Injection

仿真后端支持：

- `i2c_nack`
- `i2c_stuck`
- `uart_overrun`
- `uart_dma_timeout`
- `spi_mismatch`
- `can_bus_off`
- `selftest_fail`

其中 `i2c_stuck`、`spi_mismatch`、`can_bus_off` 会在服务循环里触发恢复逻辑，用于验证异常闭环。
