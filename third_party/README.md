# Third Party Notes

本项目首版没有直接提交供应商 HAL/CMSIS/FreeRTOS 源码，而是保留了清晰的接入边界：

- `cmake/arm-none-eabi-toolchain.cmake`: ARM 工具链入口
- `firmware/main_stm32f407.c`: 固件启动入口
- `include/` 下的公共接口：驱动、设备、服务与板级抽象

后续接入真实上板代码时，建议将以下内容补充到 `third_party/`：

- `STM32CubeF4/CMSIS`
- `STM32CubeF4/HAL_Driver`
- `FreeRTOS-Kernel`

并将当前主机仿真后端作为 `host_native` 目标保留，用于回归测试、故障注入和展示。
