// Small helpers: connect the Verilator AXI-Stream wrapper ports to axis_ptr.
#ifndef AXIS_CONNECT_HPP
#define AXIS_CONNECT_HPP

#include "axis_ptr.hpp"
#include <cstdint>
#include <vector>

template <class Top, class Ptr>
void connect_source(Top &top, Ptr &s) {
    s.tdata  = &top.s_tdata;
    s.tkeep  = &top.s_tkeep;
    s.tstrb  = &top.s_tstrb;
    s.tid    = &top.s_tid;
    s.tdest  = &top.s_tdest;
    s.tuser  = &top.s_tuser;
    s.tlast  = &top.s_tlast;
    s.tvalid = &top.s_tvalid;
    s.tready = &top.s_tready;
}

template <class Top, class Ptr>
void connect_sink(Top &top, Ptr &m) {
    m.tdata  = &top.m_tdata;
    m.tkeep  = &top.m_tkeep;
    m.tstrb  = &top.m_tstrb;
    m.tid    = &top.m_tid;
    m.tdest  = &top.m_tdest;
    m.tuser  = &top.m_tuser;
    m.tlast  = &top.m_tlast;
    m.tvalid = &top.m_tvalid;
    m.tready = &top.m_tready;
}

inline std::vector<uint8_t> counting_packet(int n) {
    std::vector<uint8_t> p(n);
    for (int i = 0; i < n; ++i) p[i] = static_cast<uint8_t>(i);
    return p;
}

#endif
