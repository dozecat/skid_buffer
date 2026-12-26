# skid_buffer

一个单级 skid buffer 的 Verilog-2005 示例：下游反压时，还能替上游多接住一拍。

视频：[流水线优化之：一步步推导 skid buffer 原理](https://www.bilibili.com/video/BV1vHS3zhENg/?share_source=copy_web&vd_source=b156b2b6549704b35ce147a97e562b59)

### 接口连接

| 信号 | 方向 | 说明 |
|---|---|---|
| `i_data` / `i_valid` | 输入 | 上游数据和有效信号 |
| `o_ready` | 输出 | 给上游的 ready |
| `o_data` / `o_valid` | 输出 | 给下游的数据和有效信号 |
| `i_ready` | 输入 | 下游的 ready |

注意 `i_ready` 从下游来、`o_ready` 给上游，方向和 data/valid 相反。

i_ready是随机数生成的。

### 仿真运行

需要的环境

```sh
# macos 或者 linux 环境
# windows 可以用 wsl
# 安装仿真工具
Verilator 5.x（测试过 5.044）
G++
GTKWave / Surfer 查看波形
```

如何运行

```sh
# cd到仿真目录
cd sim/tb/skid_buffer
# 跑仿真
make 
# 清除仿真文件
make clean
```

