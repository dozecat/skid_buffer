// Self-checking AXI4-Stream testbench for rtl/skid_buffer.v
// Clock loop and BFM call order follow vaxivip/tb/axis/axis_test.cpp.
#include "Vskid_buffer_tb.h"
#include "verilated.h"
#include "verilated_vcd_c.h"
#include "axis.hpp"
#include "axis_ptr.hpp"
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>

static bool random_ready() {
    static std::mt19937 rng(0xC0FFEEu);
    return (rng() % 100u) < 65u;
}

static void axis_connect(axis_ptr<8, 8, 1, 1> &s_axis,
                         axis_ptr<8, 8, 1, 1> &m_axis,
                         Vskid_buffer_tb *top) {
    s_axis.tdata  = &top->s_tdata;   s_axis.tkeep  = &top->s_tkeep;
    s_axis.tstrb  = &top->s_tstrb;   s_axis.tid    = &top->s_tid;
    s_axis.tdest  = &top->s_tdest;   s_axis.tuser  = &top->s_tuser;
    s_axis.tlast  = &top->s_tlast;   s_axis.tvalid = &top->s_tvalid;
    s_axis.tready = &top->s_tready;

    m_axis.tdata  = &top->m_tdata;   m_axis.tkeep  = &top->m_tkeep;
    m_axis.tstrb  = &top->m_tstrb;   m_axis.tid    = &top->m_tid;
    m_axis.tdest  = &top->m_tdest;   m_axis.tuser  = &top->m_tuser;
    m_axis.tlast  = &top->m_tlast;   m_axis.tvalid = &top->m_tvalid;
    m_axis.tready = &top->m_tready;
}

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    Verilated::traceEverOn(true);

    auto *top = new Vskid_buffer_tb;
    auto *tfp = new VerilatedVcdC;
    axis_ptr<8, 8, 1, 1> s_axis_ptr, m_axis_ptr;
    axis_connect(s_axis_ptr, m_axis_ptr, top);
    if (!s_axis_ptr.check() || !m_axis_ptr.check()) {
        std::printf("axis_ptr connection failed\n");
        return -1;
    }

    axis_master<8, 8, 1, 1> axis_mst(s_axis_ptr);
    axis_slave<8, 8, 1, 1> axis_slv(m_axis_ptr);
    axis_mst.log.quiet = true;
    axis_slv.log.quiet = true;

    top->trace(tfp, 100);
    tfp->open("waveform.vcd");
    top->axis_clk = 0;
    top->axis_rst = 1;
    top->m_tready = 0;                  // no handshake while reset is asserted
    top->eval();

    // 8 包 × 8 字节；包之间会出现 i_valid=0 的空拍。
    std::vector<uint8_t> expected(64), received;
    for (int i = 0; i < 64; ++i) expected[i] = uint8_t(i);

    int tick = 0;
    bool reset_ok = false;
    while (tick < 5000 && received.size() < expected.size()) {
        top->axis_clk = !top->axis_clk;
        ++tick;
        if (tick == 5) top->axis_rst = 0;

        if (top->axis_clk) {
            axis_mst.update_input();
            axis_slv.update_input();
        }
        top->eval();

        if (top->axis_clk) {
            if (tick == 5) {            // reset released; now send
                reset_ok = (top->s_tready == 1 && top->m_tvalid == 0);
                for (int p = 0; p < 8; ++p)
                    axis_mst.send(std::vector<uint8_t>(expected.begin() + p * 8,
                                                       expected.begin() + p * 8 + 8));
            }
            axis_slv.set_tready(random_ready());
            axis_mst.update_output();
            axis_slv.update_output();
            while (!axis_slv.empty()) {
                std::vector<uint8_t> chunk;
                axis_slv.recv(chunk);
                received.insert(received.end(), chunk.begin(), chunk.end());
            }
        }
        top->eval();
        tfp->dump(tick);
    }

    bool pass = reset_ok && (received == expected);
    std::printf("received %zu/%zu bytes; %s\n", received.size(), expected.size(),
                pass ? "ALL TESTS PASSED" : "TEST FAILED");

    tfp->close();
    delete tfp;
    delete top;
    return pass ? 0 : 1;
}
