# STM32 Multi Peripheral Framework

[中文说明](./README.zh-CN.md)

一个面向 `STM32F407` 的多外设驱动与板级软件框架示例工程，包含：

- `C` 实现的 BSP / Driver / Device / Service 分层
- `board_rev_a` / `board_rev_b` 两套板级配置
- 主机侧仿真后端，可在本机跑自检、故障注入与压测
- Python 压测器，输出 `JSONL + CSV + summary.json`
- Python Web 看板，展示吞吐、时延、故障恢复和场景结果

## 目录

- `bsp/`: 板级初始化与配置
- `drivers/`: UART / I2C / SPI / Timer / GPIO / CAN 驱动
- `devices/`: MPU6050 / AT24C02 / BH1750 / SSD1306
- `services/`: 采样、遥测、CLI、健康监控、显示刷新
- `sim/`: 主机仿真后端与故障模型
- `tools/bench/`: 压测驱动与结果汇总
- `dashboard/`: 本地 Web 看板
- `firmware/`: ARM 入口占位和后续上板编译入口
- `docs/`: 架构说明

## 主机侧构建

建议在 WSL Ubuntu 内执行：

```bash
cd /home/lio/projects/stm32-multi-periph-framework
cmake -S . -B build-linux
cmake --build build-linux -j2
ctest --test-dir build-linux --output-on-failure
```

## 运行主机仿真

```bash
cd /home/lio/projects/stm32-multi-periph-framework
./build-linux/host_native --scenario baseline --duration-ms 5000
```

可选故障注入：

```bash
./build-linux/host_native --scenario can_fault --duration-ms 5000 --fault can_bus_off --fault-duration-ms 120
```

## 运行压测

```bash
cd /home/lio/projects/stm32-multi-periph-framework
python3 tools/bench/run_bench.py
```

输出位于 `tools/results/`：

- `*_scenario.jsonl`: 原始时间序列
- `*_scenario.csv`: 结构化导出
- `latest_summary.json`: 仪表盘读取的汇总结果
- `latest_timeline.json`: 仪表盘读取的时间线

## 启动看板

```bash
cd /home/lio/projects/stm32-multi-periph-framework
python3 dashboard/server.py --host 127.0.0.1 --port 8000
```

打开 [http://127.0.0.1:8000](http://127.0.0.1:8000)。

页面上的“运行压测”按钮会触发 `tools/bench/run_bench.py`，并刷新最新结果。

## ARM 入口

当前仓库提供了 `cmake/arm-none-eabi-toolchain.cmake` 和 `firmware/main_stm32f407.c` 作为 ARM 交叉编译入口。

安装 `arm-none-eabi-gcc` 后可按下面方式扩展真实固件构建：

```bash
cmake -S . -B build-arm \
  -DSTM32_FRAMEWORK_BUILD_ARM=ON \
  -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-toolchain.cmake
cmake --build build-arm
```

首版重点是架构完整、主机可演示和压测闭环；HAL/CMSIS/FreeRTOS 的真实供应商代码建议后续按具体板卡导入到 `third_party/`。
