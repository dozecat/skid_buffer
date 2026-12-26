# skid_buffer

A tiny single-entry skid buffer in Verilog-2005: when the downstream stalls, it can hold one extra beat for the upstream.

Video (Chinese): [流水线优化之：一步步推导 skid buffer 原理](https://www.bilibili.com/video/BV1vHS3zhENg/?share_source=copy_web&vd_source=b156b2b6549704b35ce147a97e562b59)

## Interface

| Signal | Direction | Description |
|---|---|---|
| `i_data` / `i_valid` | input | data and valid from upstream |
| `o_ready` | output | ready to upstream |
| `o_data` / `o_valid` | output | data and valid to downstream |
| `i_ready` | input | ready from downstream |

Note: `i_ready` comes from downstream and `o_ready` goes upstream — opposite to the data/valid direction.

## Two states

| `ready_reg` | State | `o_ready` | `o_valid` | `o_data` |
|---|---|---|---|---|
| 1 | BYPASS | 1 | `i_valid` | `i_data` |
| 0 | SKID | 0 | 1 | `data_reg` |

`o_valid = i_valid || ~ready_reg`. On reset `ready_reg=1`.
The CE condition of `ready_reg` is `o_valid` (not `i_valid`).

## Run

```sh
make -C sim/tb/skid_buffer
```

Requires Verilator 5.x and g++. The testbench uses the vaxivip AXI4-Stream BFM:
`axis_master.send()` sends data, `axis_slave.recv()` receives it, and `set_tready()` creates backpressure.
`skid_buffer_tb.v` wraps the DUT as AXI4-Stream `s_* / m_*`: `tlast` is packed into the
data (`{tdata, tlast}`, `WIDTH=9`) so it follows the same bypass/skid path; other sidebands are constants.

The test checks the reset state and the received order of one 64-byte packet under random backpressure.
`make clean` removes build outputs; the run prints `ALL TESTS PASSED`.
