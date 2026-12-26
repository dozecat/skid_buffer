# skid_buffer

一个单级 skid buffer（带旁路的一拍缓冲）的 Verilog-2005 示例。

下游反压时，它还能替上游多接住一拍：`ready_reg=1` 走旁路直通，
`ready_reg=0` 切到 `data_reg`，同时把上游 `s_ready` 拉低。
常见于流水线、AXI 等采用 valid/ready 握手的场景。

## 怎么跑

需要 Verilator 5.x 和 g++。进入 testbench 目录后 `make`：

```sh
cd sim/tb/skid_buffer
make
```

运行后会做四项自检并生成 `waveform.vcd`。`make lint` 只做静态检查，
`make clean` 清除生成文件。

## 接口

| 信号 | 方向 | 说明 |
|---|---|---|
| `s_data` / `s_valid` | 输入 | 上游数据和有效信号 |
| `s_ready` | 输出 | 给上游的 ready |
| `m_data` / `m_valid` | 输出 | 给下游的数据和有效信号 |
| `m_ready` | 输入 | 下游的 ready |

对应到讲解视频里的名字：`s_data=i_data`、`s_valid=i_valid`、
`s_ready=o_ready`、`m_ready=i_ready`、`m_data=o_data`、`m_valid=o_valid`。

## 两个状态

| `ready_reg` | 状态 | `s_ready` | `m_valid` | `m_data` |
|---|---|---|---|---|
| 1 | BYPASS | 1 | `s_valid` | `s_data` |
| 0 | SKID | 0 | 1 | `data_reg` |

也就是 `m_valid = s_valid || ~ready_reg`。
`ready_reg` 为 1 时每个上升沿都采样 `s_data`；
`ready_reg` 变 0 后 `data_reg` 保持，等 `m_ready` 回来再放出去。

## 两个坑

1. **复位后 `ready_reg` 必须为 1**（直接进入 BYPASS）。如果复位为 0，
   `m_valid = s_valid || ~ready_reg` 会立刻变成 1，而 `data_reg`
   里还没有采到有效数据，会出现复位后的假 valid。
2. **`ready_reg` 的更新条件用 `m_valid`（即视频里的 o_valid），不要用 `s_valid`。**
   如果暂存态里已经是有效数据、下一拍上游 `s_valid=0` 而 `m_ready=1`，
   用 `s_valid` 做条件会让 `ready_reg` 一直卡在 0，无法回到旁路。
   RTL 里的 `if (m_valid) ready_reg <= m_ready;` 就是“把 o_valid 接到 CE 上”。

## 文件

```text
rtl/skid_buffer.v                         设计本体（约 40 行）
sim/tb/skid_buffer/
  skid_buffer_test.cpp                    自检 testbench
  Makefile
```

自检覆盖：复位、4 拍无背压直通、反压存 1 拍、`s_valid=0` 空拍恢复、
以及 500 拍随机 valid/ready 记分板（接收序列必须和发送序列一致）。
