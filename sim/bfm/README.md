# BFM

AXI4-Stream master / slave BFM 来自
[vaxivip](https://github.com/dozecat/vaxivip)（commit `1fcd2cf`）：

```text
axis/axis.hpp
axis/axis_ptr.hpp
axis/axis_master.hpp
axis/axis_slave.hpp
sig.hpp
log.hpp
```

`axis/axis_connect.hpp` 是为了这个小例子补的：把 `skid_buffer_tb` 的
`s_*` / `m_*` 引脚接到 `axis_ptr` 的信号指针上。
