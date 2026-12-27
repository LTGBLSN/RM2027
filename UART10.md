# UART10 导航串口协议（上位机视角）

**上位机发 14 字节速度帧，收 5 字节状态帧。** 下位机约每 5 ms 主动上报一次状态（约 200 Hz）。两个方向独立运行，无需轮询。协议没有应答（ACK），收到状态帧不能证明速度帧已送达。

| 方向 | 帧格式（按线上顺序） | 字节数 | Python `struct` 格式 |
| --- | --- | ---: | --- |
| 上位机 → STM32 | `CA` · `vx` · `vy` · `yaw_speed` · `CB` | 14 | `<BfffB` |
| STM32 → 上位机 | `DA` · `match_state` · `robot_HP` · `DB` | 5 | `<BBhB` |

- 串口使用 **115200，8N1**（8 数据位、无校验、1 停止位），关闭流控。上位机 TX 接 STM32 PE2（RX），RX 接 PE3（TX），两端共地。
- 使用原始二进制、小端序、紧密排列。下文偏移从 0 开始，十六进制示例中的空格仅用于阅读。不要发送 ASCII 十六进制字符串、额外填充字节或回车换行。
- 两种帧均无长度字段、序号、转义或 CRC。按固定长度检查首尾，载荷内也可能出现与帧头或帧尾相同的字节。

## 上位机接收比赛状态和血量

| 偏移 | 字段 | 类型 | 含义 |
| --- | --- | --- | --- |
| 0 | `header` | uint8 | 固定 `0xDA` |
| 1 | `match_state` | uint8 | `0x00` = `NO_MATCH`（非比赛），`0x01` = `MATCH`（比赛中） |
| 2–3 | `robot_HP` | int16 | 机器人血量，低字节在前。`16 00` = 22 点，`64 00` = 100 点 |
| 4 | `editor` | uint8 | 固定 `0xDB` |

### 当前固件的三种上报帧

**比赛状态和血量都由遥控器左侧拨轮模拟，尚未接入裁判系统。** 下位机用 `x = rcData.rc.ch[4]` 分别判断这两个字段。`x` 是扣除中位偏移 1024 后的有符号通道值，UART10 帧中只传判断结果。

| 拨轮值 `x` | `match_state` | `robot_HP`（十进制） | 完整帧（十六进制） |
| --- | --- | ---: | --- |
| `x < -300` | `1` 比赛中 | 22 | `DA 01 16 00 DB` |
| `-300 ≤ x ≤ 300` | `1` 比赛中 | 100 | `DA 01 64 00 DB` |
| `x > 300` | `0` 非比赛 | 100 | `DA 00 64 00 DB` |

两个边界值 `-300` 和 `300` 都属于中间一行。联调时可在独立的 USART1 调试串口（921600，8N1）查看逗号分隔的第二列 `x`，对照 UART10 收到的 5 个字节。

### 上位机如何使用状态

- **按字段独立解析。** 血量 100 在两种比赛状态下都会出现。22 和 100 是当前模拟值，协议没有定义血量百分比、满血值或低血量阈值。解码时保留完整的有符号 16 位数值。
- **区分状态和事件。** 只有 `0` 和 `1` 两个已定义的比赛状态，没有准备、倒计时或结算等细分阶段。建议首帧只记录当前状态，后续仅在 `0 → 1` 或 `1 → 0` 时触发切换事件。连续相同的帧只刷新数据和时间戳，其他状态码保留原值并标记为未知。
- **注意上电和掉线。** 首次收到遥控数据前，拨轮值默认为 0，可能直接上报 `DA 01 64 00 DB`。遥控器掉线后，发送函数未检查在线标志，可能持续上报最后的值。收到状态帧只能说明上行仍有数据，不能证明遥控器在线或比赛实际开始。
- **按字节流接收。** 保留跨读取的缓冲区，找到 `0xDA` 后等满 5 字节，检查偏移 4 是否为 `0xDB`。成功则消耗 5 字节并继续解析，失败则仅丢掉本次候选帧头，重新搜索。

## 上位机发送速度帧

| 偏移 | 字段 | 类型 | 含义 |
| --- | --- | --- | --- |
| 0 | `header` | uint8 | 固定 `0xCA` |
| 1–4 | `vx` | float32 | X 方向速度 |
| 5–8 | `vy` | float32 | Y 方向速度 |
| 9–12 | `yaw_speed` | float32 | 绕偏航轴的角速度 |
| 13 | `editor` | uint8 | 固定 `0xCB` |

三个浮点数均为 IEEE 754 单精度。头文件将它们描述为世界坐标系下的云台速度。**源码未注明线速度和角速度的单位、各轴正方向及取值范围**，联调前需与下位机确认。当前接收回调将数据复制到 `navrx_packet`，工程中尚未找到使用该数据的运动控制逻辑。

当 `(vx, vy, yaw_speed) = (1.0, -0.5, 0.25)` 时，完整帧为

```text
CA 00 00 80 3F 00 00 00 BF 00 00 80 3E CB
```

**发送时序**　每帧用一次 `write()` 连续写入 14 字节，帧间留出串口空闲和 DMA 重启时间。不要拼接多帧连续写入，也不要在帧内插入延时。固件未规定下行频率，首次联调建议每 10 ms 发一帧（100 Hz），单帧在线路上约占 1.22 ms。

## Python 编解码与自测

以下示例仅依赖标准库。将 `pack_nav(...)` 返回的字节直接写入串口。每个串口保留一个 `bytearray`，将每次读到的字节交给 `feed_status`，返回值为本次解出的所有 `(match_state, robot_HP)`。

```python
import struct

NAV = struct.Struct("<BfffB")
STATUS = struct.Struct("<BBhB")
NO_MATCH, MATCH = 0, 1
MATCH_NAMES = {NO_MATCH: "非比赛", MATCH: "比赛中"}

def pack_nav(vx, vy, yaw_speed):
    return NAV.pack(0xCA, vx, vy, yaw_speed, 0xCB)

def feed_status(buf, chunk):
    buf.extend(chunk)
    frames = []
    while buf:
        start = buf.find(b"\xDA")
        if start < 0:
            buf.clear()
            break
        del buf[:start]
        if len(buf) < STATUS.size:
            break
        _, state, hp, tail = STATUS.unpack_from(buf)
        if tail != 0xDB:
            del buf[0]
            continue
        frames.append((state, hp))
        del buf[:STATUS.size]
    return frames

assert (NAV.size, STATUS.size) == (14, 5)
assert pack_nav(1.0, -0.5, 0.25) == bytes.fromhex(
    "CA 00 00 80 3F 00 00 00 BF 00 00 80 3E CB"
)
buf = bytearray()
# 先读到噪声和半帧，再一次读到剩余字节和两帧完整数据
assert feed_status(buf, bytes.fromhex("FF DA 01 16")) == []
frames = feed_status(buf, bytes.fromhex("00 DB DA 01 64 00 DB DA 00 64 00 DB"))
assert frames == [(MATCH, 22), (MATCH, 100), (NO_MATCH, 100)]
assert [MATCH_NAMES.get(s, "未知") for s, hp in frames] == ["比赛中", "比赛中", "非比赛"]
# 以下为人工构造的测试帧，验证错误帧尾后的重新同步和有符号解析
assert feed_status(buf, bytes.fromhex("DA 00 DA 01 FF FF DB")) == [(MATCH, -1)]
```

## 下位机实现与排查

- **状态来源**　`code_mf/Src/remote_control.c` 的 `dbus_frame_parse()` 读取 UART5 的 DBUS 帧末两字节并减去 1024。`code_mf/Src/GET_RC_TASK.c` 约每 1 ms 将拨轮值复制到 `rcData.rc.ch[4]`。`code_mf/Src/ERROR_DETECTION.c` 在超过 500 ms 未更新遥控接收时间时标记离线，未清空拨轮值。
- **接收**　`Core/Src/main.c` 启动 `HAL_UARTEx_ReceiveToIdle_DMA`。`code_mf/Src/remote_control.c` 中的 `HAL_UARTEx_RxEventCallback` 在当前 `DBUS` 配置下检查 USART10 的长度和首尾，校验通过后复制数据并尝试重启接收。28 字节是 DMA 缓冲区容量，单帧始终为 14 字节。半传输和空闲事件可能使同一帧被复制两次。
- **停收风险**　半包、粘包或错误首尾可能进入 `HAL_UART_ErrorCallback`。该函数未处理 USART10，普通模式 DMA 在空闲或传输完成后可能无法继续接收。若上报正常但下行数据不再更新，检查 `navrx_packet` 和接收 DMA 是否已重启。
- **发送**　`code_mf/Src/AUTO_AIM_TASK.c` 中的 `AUTO_AIM_TASK()` 循环调用 `sent_nav_data_update()`，通过 `HAL_UART_Transmit_DMA(&huart10, ...)` 发出 5 字节，然后任务执行 `osDelay(5)`。发送结果未检查，实际周期可能有抖动。
- **定义**　串口配置见 `Core/Src/usart.c` 的 `MX_USART10_UART_Init()`。帧结构见 `code_mf/Inc/AUTO_AIM_TASK.h` 的 `struct navrx` 和 `struct navtx`。同文件中的 `ReceivePacket` 和 `SentPacket` 属于 UART7 自瞄协议。
