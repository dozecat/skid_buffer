# skid_buffer

一个单级 skid buffer 的 Verilog-2005 示例：下游反压时，还能替上游多接住一拍。

视频：[流水线优化之：一步步推导 skid buffer 原理](https://www.bilibili.com/video/BV1vHS3zhENg/?share_source=copy_web&vd_source=b156b2b6549704b35ce147a97e562b59)

## 接口

| 信号 | 方向 | 说明 |
|---|---|---|
| `i_data` / `i_valid` | 输入 | 上游数据和有效信号 |
| `o_ready` | 输出 | 给上游的 ready |
| `o_data` / `o_valid` | 输出 | 给下游的数据和有效信号 |
| `i_ready` | 输入 | 下游的 ready |

注意 `i_ready` 从下游来、`o_ready` 给上游，方向和 data/valid 相反。

## 两个状态

| `ready_reg` | 状态 | `o_ready` | `o_valid` | `o_data` |
|---|---|---|---|---|
| 1 | BYPASS | 1 | `i_valid` | `i_data` |
| 0 | SKID | 0 | 1 | `data_reg` |

`o_valid = i_valid || ~ready_reg`。复位时 `ready_reg=1`；
`ready_reg` 的 CE 条件是 `o_valid`（不要用 `i_valid`）。

## 怎么跑

```sh
make -C sim/tb/skid_buffer
```

需要 Verilator 5.x 和 g++。testbench 用 vaxivip 的 AXI4-Stream BFM：
`axis_master.send()` 发数据，`axis_slave.recv()` 收数据，`set_tready()` 造反压。
`skid_buffer_tb.v` 把 DUT 包成 AXI4-Stream 的 `s_* / m_*`。DUT 只处理
`tdata/tvalid/tready`；wrapper 用一个 1-bit 寄存器让 `tlast` 跟着 data 走，
使反压后 packet 结尾仍然正确（其余 sideband 固定为常量）。

测试内容：复位状态、一个 64 字节 packet 在随机反压下的顺序比对。
`make clean` 清理，输出带有 `ALL TESTS PASSED`。
