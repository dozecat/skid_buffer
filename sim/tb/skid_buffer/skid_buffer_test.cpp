// Self-checking AXI4-Stream testbench for rtl/skid_buffer.v
// Clock-loop and BFM call order follow vaxivip/tb/axis/axis_test.cpp.
#include "Vskid_buffer_tb.h"
#include "verilated.h"
#include "verilated_vcd_c.h"
#include "axis.hpp"
#include "axis_ptr.hpp"
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>

using AXIS = axis_ptr<8, 8, 1, 1>;
using AXIS_MASTER = axis_master<8, 8, 1, 1>;
using AXIS_SLAVE = axis_slave<8, 8, 1, 1>;

static void axis_connect(AXIS &s_axis, AXIS &m_axis, Vskid_buffer_tb *top) {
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
    AXIS s_axis_ptr, m_axis_ptr;
    axis_connect(s_axis_ptr, m_axis_ptr, top);
    if (!s_axis_ptr.check() || !m_axis_ptr.check()) {
        std::printf("axis_ptr connection failed\n");
        return -1;
    }

    AXIS_MASTER axis_mst(s_axis_ptr);
    AXIS_SLAVE axis_slv(m_axis_ptr);
    axis_mst.log.quiet = true;
    axis_slv.log.quiet = true;

    top->trace(tfp, 100);
    tfp->open("waveform.vcd");
    top->axis_clk = 0;
    top->axis_rst = 1;
    axis_slv.set_tready(false);   // do not sink the reset-cycle x->valid transient
    top->m_tready = 0;
    top->eval();

    // 64 bytes in eight 8-byte packets: packet boundaries add valid bubbles.
    std::vector<uint8_t> expected, received;
    std::vector<std::vector<uint8_t>> packets(8, std::vector<uint8_t>(8));
    for (int p = 0; p < 8; ++p) {
        for (int i = 0; i < 8; ++i) {
            packets[p][i] = uint8_t(p * 8 + i);
            expected.push_back(packets[p][i]);
        }
    }

    uint64_t tick_count = 0, clock_count = 0;
    int sent = 0, recv = 0, blocked = 0, skid_cycles = 0;
    bool reset_ok = false;
    const uint64_t max_ticks = 5000;
    std::mt19937 rng(0xC0FFEEu);

    while (!Verilated::gotFinish() && tick_count < max_ticks &&
           received.size() < expected.size()) {
        top->axis_clk = !top->axis_clk;
        tick_count++;
        if (tick_count == 5) top->axis_rst = 0;

        if (top->axis_clk) {
            axis_mst.update_input();
            axis_slv.update_input();
            if (top->s_tvalid && top->s_tready) ++sent;
            if (top->m_tvalid && top->m_tready) ++recv;
            if (!top->s_tready) ++skid_cycles;
        }
        top->eval();

        if (top->axis_clk) {
            clock_count++;
            if (clock_count == 3) {
                reset_ok = (top->s_tready == 1 && top->m_tvalid == 0);
                if (!reset_ok)
                    std::printf("FAIL: reset state (o_ready=%d o_valid=%d)\n",
                                top->s_tready, top->m_tvalid);
                for (auto &packet : packets) axis_mst.send(packet);
            }

            // Random receiver backpressure: roughly 65% ready.
            bool m_ready = (rng() % 100u) < 65u;
            if (!m_ready) ++blocked;
            axis_slv.set_tready(m_ready);
            axis_mst.update_output();
            axis_slv.update_output();

            while (!axis_slv.empty()) {
                std::vector<uint8_t> chunk;
                axis_slv.recv(chunk);
                received.insert(received.end(), chunk.begin(), chunk.end());
            }
        }
        top->eval();
        tfp->dump(tick_count);
    }

    bool pass = reset_ok && (received == expected) && (sent == int(expected.size())) &&
                (recv == int(expected.size())) && (blocked > 0) && (skid_cycles > 0);
    std::printf("skid_buffer: sent=%d recv=%d blocked_cycles=%d skid_cycles=%d\n",
                sent, recv, blocked, skid_cycles);
    std::printf("received matches expected: %s\n",
                received == expected ? "yes" : "no");
    std::printf("%s\n", pass ? "ALL TESTS PASSED" : "TEST FAILED");

    tfp->close();
    delete tfp;
    delete top;
    return pass ? 0 : 1;
}
