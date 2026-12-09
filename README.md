# XCX_1.0 — 2026 SAST 学习板驱动库与综合演示

基于 **STM32F411CEU6 + STM32CubeMX + CLion/CMake** 的模块化工程。按照
`Core / Drivers / Libraries / BSP / App` 分层，封装了矩阵键盘、蜂鸣器、UART、
RGB/LED、定时器（PWM + 输入捕获）、ADC（TIM 触发 + DMA）、I²C 总线与
I²C 超声波传感器，并使用 ST7735S（128×160，8 针 SPI）作为显示与人机界面。

> 说明：参考架构中的 `*.cpp` 在本工程中用 **C11** 实现（`app_main.c` /
> `app_tasks.c`），避免引入 C++ 运行库，便于与 CubeMX 生成的 HAL 工程直接链接。
> 目录与职责划分与参考架构一致。

---

## 1. 快速开始

1. 用 CLion 打开 `XCX/XCX_1.0`（CMake preset 选 `Debug`）。
2. 直接构建：`build/Debug/XCX_1.0.elf`。
3. 下载/调试沿用你原有的 **OpenOCD (PWLINK)** 运行配置，本工程没有修改
   `.idea/` 与 `stm32f411.cfg`。
4. 上电后显示启动页。`KEY1` 或矩阵键 `*` 下一项，`KEY2` 或矩阵键 `#` 上一项；
   在 DISPLAY 页也可按矩阵键 `1`–`8` 直接跳到对应场景；串口 `TASK 1`–`TASK 8` 同样有效。

命令行构建：

```bash
cmake --build build/Debug -j 8
```

---

## 2. 硬件资源映射（依据《学习板原理图》）

| 功能 | 引脚 | 配置 | 备注 |
|---|---|---|---|
| LED1 / LED2 | PC14 / PC15 | GPIO 推挽输出 | 高电平点亮 |
| RGB R/G/B | PA0 / PA1 / PA2 | TIM2_CH1/2/3，AF1，20 kHz PWM | 共阴，高电平点亮 |
| 蜂鸣器 BEEP | PA3 | TIM9_CH2，AF3，1 MHz 计数 | S8050 驱动，高电平响 |
| TFT SCL | PA5 | SPI1_SCK，AF5 | 12 MHz（96 MHz / 8） |
| TFT SDA | PA7 | SPI1_MOSI，AF5 | 仅发送 |
| TFT RES | PA6 | GPIO 推挽输出 | |
| TFT DC | PB0 | GPIO 推挽输出 | |
| TFT CS | — | 板上直接接地 | 驱动不控制 CS |
| TFT BL | — | 未连接 | 背光常亮 |
| 矩阵行 ROW1..4 | PB1 / PB2 / PB10 / PB12 | GPIO 推挽输出 | 逐行扫描，高有效 |
| 矩阵列 COL1..4 | PA8 / PB15 / PB14 / PB13 | GPIO 输入，下拉 | 按下读到高 |
| KEY1 / KEY2 | PA11 / PA12 | GPIO 输入，下拉 | 板上 1 k 下拉、按键接 3V3（驱动自动识别极性） |
| UART1 TX/RX | PA9 / PA10 | USART1，AF7，115200 8N1 | RX 中断 + 512 B 环形缓冲 |
| I²C SCL/SDA | PB6 / PB7 | I2C1，AF4，100 kHz | 超声波/陀螺仪接口 |
| HC-SR04 TRIG | PB9 | GPIO 推挽输出 | 12 µs 触发脉冲 |
| HC-SR04 ECHO | PB8 | TIM4_CH3，AF2，输入捕获 | 1 MHz 计数 |
| ADC 输入 | PA4 | ADC1_IN4，模拟 | 板上四阶 RC 低通输出 |
| DAC/测试信号 | PB4 | TIM3_CH1，AF2，PWM | 经 R10..R13/C1..C4 低通到 PA4 |
| PWM 输出 | PB5 | TIM3_CH2，AF2 | 可与 PB8 跳线自测 |

**时钟树**：HSI 16 MHz → PLL（M=8，N=192，P=4，Q=8）→ SYSCLK **96 MHz**；
AHB 96 MHz，APB1 48 MHz（定时器时钟 96 MHz），APB2 96 MHz；Flash 3 WS。

---

## 3. 目录结构

```
XCX_1.0/
├── Core/                     # CubeMX 生成（HAL 初始化、中断向量、时钟）
├── Drivers/                  # STM32F4 HAL + CMSIS
├── Libraries/
│   └── ST7735S/              # ST7735S 驱动 + 6x12/8x16/12x24 ASCII 字库
│       ├── st7735.c
│       ├── st7735.h
│       └── st7735_font.h     # 字模来自 SAST 社团 ST7735 库（zzy, 2025）
├── BSP/
│   ├── bsp_system.c/.h       # 96 MHz 时钟、DWT 微秒延时、tick
│   ├── bsp_tft.c/.h          # 屏幕端口、页眉/页脚、启动页
│   ├── bsp_led.c/.h          # LED 与 TIM2 RGB PWM
│   ├── bsp_buzzer.c/.h       # TIM9 蜂鸣器音调
│   ├── bsp_key.c/.h          # 4x4 矩阵 + KEY1/2，消抖与事件队列
│   ├── bsp_uart.c/.h         # USART1 环形缓冲、帧协议、printf 重定向
│   ├── bsp_timer.c/.h        # TIM3 PWM/测试信号，TIM4 输入捕获
│   ├── bsp_adc.c/.h          # ADC1 + TIM3_TRGO + DMA，直流/交流统计
│   ├── bsp_i2c.c/.h          # I2C1 读写、扫描、总线恢复
│   └── bsp_sonar.c/.h        # HC-SR04 + SRF02/RCWL-1601（I²C）统一接口
├── App/
│   ├── app_main.c/.h         # 调度器、菜单、串口命令
│   └── app_tasks.c/.h        # 8 个场景任务
├── XCX_1.0.ioc               # CubeMX 配置（可直接重新生成）
└── CMakeLists.txt            # 已加入 Libraries/BSP/App 源文件与头文件路径
```

---

## 4. 驱动 API 速查

### 4.1 系统 / 延时（`bsp_system.h`）

```c
void     bsp_system_clock_init(void);  // 已是 96 MHz 时自动跳过
void     bsp_system_init(void);        // 使能 DWT 周期计数器
uint32_t bsp_millis(void);
uint32_t bsp_micros(void);
void     bsp_delay_us(uint32_t us);
void     bsp_delay_ms(uint32_t ms);
```

### 4.2 TFT（`st7735.h` / `bsp_tft.h`）

```c
void st7735_init(void);
void st7735_set_rotation(uint8_t rot);         // ST7735_ROT_0/90/180/270
void st7735_fill(uint16_t color);
void st7735_fill_rect(x, y, w, h, color);
void st7735_draw_pixel / _hline / _vline / _rect / _line / _circle / _fill_circle
void st7735_draw_char(x, y, ch, fg, bg, size); // size = 12 / 16 / 24
void st7735_draw_string(x, y, str, fg, bg, size);
void st7735_printf(x, y, fg, bg, size, fmt, ...);

void bsp_tft_init(void);
void bsp_tft_header(const char *title);        // 深蓝页眉
void bsp_tft_footer(const char *hint);         // 灰色页脚
void bsp_tft_content_clear(void);
void bsp_tft_splash(void);
```

颜色使用 RGB565，提供 `ST7735_BLACK/WHITE/RED/GREEN/BLUE/YELLOW/CYAN/
MAGENTA/ORANGE/GRAY/DGRAY/NAVY/TEAL` 以及 `ST7735_RGB565(r,g,b)`。

### 4.3 键盘（`bsp_key.h`）

```c
void     bsp_key_init(void);
void     bsp_key_scan(uint32_t now_ms);   // 每 5 ms 调用
uint8_t  bsp_key_pop(bsp_key_event_t *ev); // 事件：code/pressed/time_ms
uint16_t bsp_key_state(void);              // 位图，bit0..15 矩阵，16/17 KEY1/2
uint8_t  bsp_key_down(uint8_t code);
char     bsp_key_char(uint8_t code);       // '1'..'9','A'..'D','*','0','#'
```

键位排布：

```
1 2 3 A
4 5 6 B
7 8 9 C
* 0 # D
```

### 4.4 蜂鸣器（`bsp_buzzer.h`）

```c
void bsp_buzzer_tone(uint16_t freq_hz, uint8_t duty_percent); // 0 Hz = 关
void bsp_buzzer_off(void);
void bsp_buzzer_note(uint8_t note);  // 1..7 = Do..Si (C5..B5)
```

### 4.5 UART（`bsp_uart.h`）

```c
void bsp_uart_init(void);
uint16_t bsp_uart_available(void);
int  bsp_uart_read(void);
void bsp_uart_write(const void *data, uint16_t len);
int  bsp_uart_printf(const char *fmt, ...);
int  bsp_uart_getline(char *buf, uint16_t max_len);
void bsp_uart_send_frame(const char *payload); // $payload*CS\r\n
uint8_t bsp_uart_checksum(const char *s, uint16_t len);
```

`printf()` 已通过 `__io_putchar` 重定向到 USART1。

### 4.6 定时器（`bsp_timer.h`）

```c
void bsp_timer_pwm(uint32_t freq_hz, uint16_t duty_permille); // TIM3_CH2/PB5
void bsp_timer_sig_dc(uint16_t duty_permille);                // TIM3_CH1/PB4
void bsp_timer_sig_square(uint32_t tone_hz);                  // PWM-DAC 交流信号
void bsp_timer_sig_off(void);
void bsp_timer_set_carrier(uint32_t freq_hz);                 // ADC 触发频率
uint32_t bsp_timer_carrier(void);

void bsp_timer_ic_start(void);                                // TIM4_CH3/PB8
uint8_t bsp_timer_ic_read(uint32_t *freq_hz, uint16_t *duty_permille);

void bsp_timer_echo_mode(uint8_t on);                         // HC-SR04 ECHO
uint8_t bsp_timer_echo_width(uint32_t *width_us);
void bsp_timer_ic_stop(void);
```

### 4.7 ADC（`bsp_adc.h`）

```c
void bsp_adc_init(void);
uint8_t bsp_adc_start(uint32_t sample_rate_hz); // 1k..50k，512 点
void bsp_adc_stop(void);
uint8_t bsp_adc_ready(void);
void bsp_adc_stats(uint16_t *min_mv, uint16_t *max_mv,
                   uint16_t *mean_mv, uint16_t *rms_mv);
const uint16_t *bsp_adc_buffer(void);
```

ADC 由 **TIM3 TRGO（更新事件）** 硬件触发，DMA2 Stream0 循环/单块采集；
`bsp_adc_start(fs)` 修改 TIM3 ARR 即可改变采样率，无需改 ADC 时钟。

### 4.8 I²C 与超声波（`bsp_i2c.h` / `bsp_sonar.h`）

```c
uint8_t bsp_i2c_scan(uint8_t *found, uint8_t max_devices);
uint8_t bsp_i2c_write/read/write_reg/read_reg(...);
uint8_t bsp_i2c_probe(uint8_t addr);
void    bsp_i2c_bus_recover(void);

void        bsp_sonar_init(void);
sonar_src_t bsp_sonar_detect(void);   // 0x70 -> SRF02, 0x57 -> RCWL-1601,
                                      // 都没有则回退到 HC-SR04
uint8_t     bsp_sonar_read_mm(uint16_t *mm);
uint8_t     bsp_sonar_set_source(sonar_src_t src);
const char *bsp_sonar_name(sonar_src_t src);
```

---

## 5. 综合演示（8 个场景）

| # | 场景 | 内容 | 操作 |
|---|---|---|---|
| 1 | DISPLAY | 色条、6×12/8×16/12×24 字体、矩形/圆/线、动画方块 | K1/K2 |
| 2 | KEYPAD | 4×4 矩阵实时高亮、按键字符、计数 | 任意键 |
| 3 | RGB LED | 7 色渐变、PWM 调光、LED1/2 闪烁 | `A` 自动/暂停，`1`-`7` 定色，`0` 关 |
| 4 | BUZZER | Do..Si 音阶、非阻塞旋律、频率显示 | `A` 旋律，`1`-`7` 音符，`0` 静音 |
| 5 | TIMER | PB5 PWM 频率/占空比可调；PB8 输入捕获测频/占空比 | `A` 频率，`B` 占空比，`C` 捕获 |
| 6 | UART | 115200 命令、帧协议、回显 | `A` 发 PING，`B` 发 STATUS |
| 7 | ADC | 直流/25 Hz 方波，5/10/20 kHz 采样，均值/RMS/最值/波形 | `A` 模式，`B` 采样率，`C` 运行 |
| 8 | SONAR | HC-SR04 / SRF02 / RCWL-1601 测距、最值、条形图 | `A` 切换传感器源 |

**任务切换**：
* `KEY1` / 矩阵键 `*`：下一项；
* `KEY2` / 矩阵键 `#`：上一项；
* DISPLAY 页按矩阵键 `1`–`8`：直接跳转到场景 1–8；
* 串口 `TASK 1`–`TASK 8`：直接跳转到对应场景（1 = DISPLAY）。

> KEY1/KEY2 的极性由 BSP 上电自动识别：板上为 **1 kΩ 下拉 + 按键接 3V3**
> （按下为高），同时也兼容 1 kΩ 上拉 + 按键接 GND 的版本。若自行改板，无需
> 改代码，只要保留空闲态偏置即可。

### 串口命令

纯文本（以 `\n` 结尾）或带校验帧：

```
$PAYLOAD*CS\r\n      CS = PAYLOAD 所有字节 XOR，两位十六进制
```

命令列表：

```
TASK 1..8       切换场景（对应屏幕上的 1..8）
NEXT / PREV     下一个 / 上一个场景
PING            返回 $PONG*CS
LED r g b       设置 RGB（0..255）
BUZ f [d]       蜂鸣器频率/占空比
ADC             返回 ADC,mean,rms,min,max
SONAR           返回 SONAR,<mm>
I2C             扫描 I²C 总线
HELP            帮助
```

---

## 6. 关于 I²C 超声波传感器

板上标注“IIC 陀螺仪”的接口（PB6/PB7 + 3V3/GND）同时可接 I²C 超声波模块。
本驱动实现了两类常见协议：

* **SRF02 / SRF08 兼容（0x70）**：写 `{0x00, 0x51}` 启动 cm 测距，70 ms 后读
  `0x02..0x03` 两字节（高字节在前）。
* **RCWL-1601（0x57）**：写 `{0x00, 0x01}`，100 ms 后读 `0x00..0x01` 两字节。

上电时 `bsp_sonar_detect()` 会先探测 0x70、再探测 0x57；若都不存在则自动
使用板载 HC-SR04（TRIG=PB9，ECHO=PB8）。如果你的模块协议不同（例如
VL53L0X、GY-US42、US-100），只需在 `bsp_sonar.c` 中增加一个读函数并在
`bsp_sonar_read_mm()` 里分支即可，上层 App 不用改。

> HC-SR04 的 ECHO 为 5 V 电平，请确认模块与 PB8 的电平兼容性；不确定时建议
> 加电阻分压或使用 3.3 V 版本模块。

---

## 7. CubeMX 再生成说明

`.ioc` 已配置好全部引脚与外设，可直接用 CubeMX 打开并 **Generate Code**。
以下内容位于 `USER CODE` 区域或 BSP 中，重新生成不会丢失：

* `Core/Src/main.c` 的 `app_early_init()` / `app_init()` / `app_loop()` 调用；
* 所有 `BSP/`、`App/`、`Libraries/` 源文件（不属于 CubeMX 管理）；
* 根 `CMakeLists.txt` 中的源文件/头文件路径（该文件只生成一次，之后由用户维护）。

BSP 会在初始化时**再次**配置定时器通道、GPIO 复用和 TIM3 TRGO，因此即使
CubeMX 工程中的通道模式被改动，固件仍能按本工程的方式工作。

---

## 8. 常见问题

| 现象 | 排查 |
|---|---|
| 白屏/花屏 | 检查 PA5/PA7/PA6/PB0；板上 CS 必须为低（本板已接地）；SPI 12 MHz |
| 颜色反相 | 在 `st7735_init()` 里加 `0x21`（INVON）或改 gamma |
| 图像偏移 1–2 px | 修改 `st7735.c` 的 `ST7735_X_OFFSET/ST7735_Y_OFFSET` |
| ADC 波形平直 | 确认 PB4→R10…→PA4 链路、TIM3 TRGO 已启动、`bsp_adc_start()` 被调用 |
| 输入捕获无读数 | 用跳线把 PB5 接到 PB8；确认任务 5 的 `C` 为 ON |
| 超声无数据 | 串口 `I2C` 扫描地址；HC-SR04 检查 5 V 供电与 TRIG/ECHO |
| I²C 卡死 | 驱动已内置 9 个 SCL 脉冲的总线恢复 |
| KEY1/KEY2 无反应 | 看 KEYPAD 页眉 `AH`/`AL`：`AH` = 高有效（空闲低，板上默认），`AL` = 低有效（空闲高）；再确认按键接在 PA11/PA12 |
| 串口无回显 | ① PC 的 TX 接板上 UART1 的 RX（PA10），PC 的 RX 接 TX（PA9），GND 必须共地；② 进入 UART 场景时板子会打印 `[UART PAGE] alive`，能看到说明 TX 正常；③ 发送任意行，未知命令会回显 `ECHO:<内容>`，UART 页底部有 `RX/TX` 字节计数 |

---

## 9. 许可与致谢

* ST7735S 初始化序列与 ASCII 字模参考 SAST 社团 `sast_lib_st7735s`
  （作者 zzy，2025-07-12），已在其基础上重写为带批量传输与裁剪的驱动。
* HAL 驱动与启动文件由 STM32CubeMX 生成，遵循 ST 的许可。
