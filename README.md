# skid_buffer

一个单级 skid buffer（带旁路的一拍缓冲）的 Verilog-2005 示例。

下游反压时，它还能替上游多接住一拍：`ready_reg=1` 走旁路直通，
`ready_reg=0` 切到 `data_reg`，同时把上游 `o_ready` 拉低。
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
| `i_data` / `i_valid` | 输入 | 上游数据和有效信号 |
| `o_ready` | 输出 | 给上游的 ready |
| `o_data` / `o_valid` | 输出 | 给下游的数据和有效信号 |
| `i_ready` | 输入 | 下游的 ready |

端口命名和讲解视频一致。注意 `i_ready` 是从下游来的输入、`o_ready` 是给上游的输出
（ready 的方向和 valid/data 相反）。

## 两个状态

| `ready_reg` | 状态 | `o_ready` | `o_valid` | `o_data` |
|---|---|---|---|---|
| 1 | BYPASS | 1 | `i_valid` | `i_data` |
| 0 | SKID | 0 | 1 | `data_reg` |

也就是 `o_valid = i_valid || ~ready_reg`。
`ready_reg` 为 1 时每个上升沿都采样 `i_data`；
`ready_reg` 变 0 后 `data_reg` 保持，等 `i_ready` 回来再放出去。

## 两个坑

1. **复位后 `ready_reg` 必须为 1**（直接进入 BYPASS）。如果复位为 0，
   `o_valid = i_valid || ~ready_reg` 会立刻变成 1，而 `data_reg`
   里还没有采到有效数据，会出现复位后的假 valid。
2. **`ready_reg` 的更新条件用 `o_valid`，不要用 `i_valid`。**
   如果暂存态里已经是有效数据、下一拍上游 `i_valid=0` 而 `i_ready=1`，
   用 `i_valid` 做条件会让 `ready_reg` 一直卡在 0，无法回到旁路。
   RTL 里的 `if (o_valid) ready_reg <= i_ready;` 就是“把 o_valid 接到 CE 上”。

## AXI4-Stream BFM

`sim/bfm` 是 [vaxivip](https://github.com/dozecat/vaxivip) 的 AXI4-Stream master/slave，
来源 commit 为 `1fcd2cf`。testbench 用 `axis_master.send()` 发数据、`axis_slave.recv()`
取数据，用 `axis_slave.set_tready()` 造反压。

`rtl/skid_buffer.v` 的接口仍是前面这些 `i_* / o_*`；`sim/tb/skid_buffer/skid_buffer_tb.v`
把 DUT 接成 AXI4-Stream 的 `s_* / m_*`。这个演示只处理 `tdata/tvalid/tready`：
wrapper 的收端 sideband 固定为 `tkeep=1`、`tstrb=1`、`tlast=1`、`tid=tdest=tuser=0`，
每个握手 beat 当作一个单拍 packet。

## 文件

```text
rtl/skid_buffer.v
sim/bfm/axis/                         vaxivip AXI4-Stream BFM + axis_connect
sim/bfm/sig.hpp, log.hpp
sim/tb/skid_buffer/skid_buffer_tb.v   AXI4-Stream wrapper
sim/tb/skid_buffer/skid_buffer_test.cpp
sim/tb/skid_buffer/Makefile
```

自检覆盖：复位、4 拍无背压直通、反压存 1 拍、`i_valid=0` 空拍恢复、
以及 500 拍随机 valid/ready（接收序列必须和发送序列一致）。
