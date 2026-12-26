// Self-checking AXI4-Stream testbench for rtl/skid_buffer.v.
// Uses the axis_master / axis_slave BFMs under sim/bfm.
#include "Vskid_buffer_tb.h"
#include "verilated.h"
#include "verilated_vcd_c.h"

#include "axis.hpp"
#include "axis_connect.hpp"
#include "axis_ptr.hpp"

#include <cstdint>
#include <cstdio>
#include <memory>
#include <random>
#include <string>
#include <vector>

static int failures = 0;

static void check(bool ok, const std::string &what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what.c_str());
        ++failures;
    }
}

struct Bench {
    Vskid_buffer_tb top;
    VerilatedVcdC vcd;
    axis_ptr<8, 8, 1, 1> s_ptr, m_ptr;
    std::unique_ptr<axis_master<8, 8, 1, 1>> src;
    std::unique_ptr<axis_slave<8, 8, 1, 1>> sink;

    unsigned long long tick = 0;
    int cycles = 0;
    int in_hs = 0, out_hs = 0;
    std::vector<uint8_t> rx;

    Bench() {
        connect_source(top, s_ptr);
        connect_sink(top, m_ptr);
        check(s_ptr.check() && m_ptr.check(), "axis_ptr connections");
        src = std::make_unique<axis_master<8, 8, 1, 1>>(s_ptr);
        sink = std::make_unique<axis_slave<8, 8, 1, 1>>(m_ptr);
        src->log.quiet = sink->log.quiet = true;
        top.axis_clk = 0;
        top.axis_rst = 1;
        top.eval();
        top.trace(&vcd, 99);
        vcd.open("waveform.vcd");
    }

    ~Bench() { vcd.close(); }

    void set_ready(bool ready) {
        sink->set_tready(ready);
        *m_ptr.tready = ready;
        top.eval();
    }

    void cycle() {
        top.axis_clk = 1;
        src->update_input();
        sink->update_input();

        // Sample in the cycle right before the rising edge: these are the
        // handshakes that the edge will commit.
        if (top.s_tvalid && top.s_tready) ++in_hs;
        if (top.m_tvalid && top.m_tready) ++out_hs;

        top.eval();
        src->update_output();
        sink->update_output();
        top.eval();
        top.axis_clk = 0;
        top.eval();
        vcd.dump(++tick);
        ++cycles;

        while (!sink->empty()) {
            std::vector<uint8_t> chunk;
            sink->recv(chunk);
            rx.insert(rx.end(), chunk.begin(), chunk.end());
        }
    }

    void reset() {
        check(src->tx_queue.empty() && src->tx_buf.empty() && sink->empty(),
              "reset only when previous test is drained");
        top.axis_rst = 1;
        set_ready(true);
        for (int i = 0; i < 3; ++i) cycle();
        top.axis_rst = 0;
        top.eval();
        rx.clear();
        in_hs = out_hs = 0;
        check(top.s_tready == 1 && top.m_tvalid == 0,
              "after reset: o_ready=1 and o_valid=0");
    }

    void drain(size_t want, int limit = 1000) {
        for (int i = 0; i < limit && rx.size() < want; ++i) {
            set_ready(true);
            cycle();
        }
    }
};

static void test_passthrough(Bench &t) {
    t.reset();
    std::vector<uint8_t> pkt = {0x10, 0x11, 0x12, 0x13};
    t.src->send(pkt);
    t.drain(pkt.size());
    check(t.rx == pkt, "pass-through received sequence matches sent sequence");
    check(t.in_hs == 4 && t.out_hs == 4, "pass-through: 4 in / 4 out");
    check(t.top.m_tvalid == 0, "pass-through output is idle after drain");
    if (failures == 0) std::printf("PASS  pass-through: 4 in / 4 out\n");
}

static void test_backpressure(Bench &t) {
    t.reset();
    t.set_ready(false);
    t.src->send(std::vector<uint8_t>{0xA5});

    t.cycle();                      // BFM starts driving tvalid after this edge
    t.cycle();                      // accepted into skid; ready_reg -> 0
    check(t.top.s_tready == 0 && t.top.m_tvalid == 1 && t.top.m_tdata == 0xA5,
          "SKID state holds one beat after downstream backpressure");
    check(t.in_hs == 1 && t.out_hs == 0, "exactly one input beat is held");

    for (int i = 0; i < 2; ++i) {
        t.cycle();
        check(t.top.m_tvalid == 1 && t.top.m_tdata == 0xA5 && t.top.s_tready == 0,
              "stored beat remains stable while m_ready is low");
    }

    t.set_ready(true);
    t.cycle();                      // release with i_valid=0 (bubble)
    check(t.top.s_tready == 1 && t.top.m_tvalid == 0,
          "bubble release returns to BYPASS (CE must be o_valid, not i_valid)");
    check(t.rx == std::vector<uint8_t>{0xA5}, "stored beat is delivered on release");

    t.src->send(std::vector<uint8_t>{0x5A});
    t.drain(2);
    check(t.rx == std::vector<uint8_t>{0xA5, 0x5A},
          "new beat flows after recovery");
    check(t.in_hs == 2 && t.out_hs == 2, "backpressure: 2 in / 2 out");
    if (failures == 0) std::printf("PASS  backpressure + bubble recovery\n");
}

static void test_random(Bench &t) {
    t.reset();
    std::mt19937 rng(0xC0FFEEu);
    std::vector<uint8_t> expected;

    for (int p = 0; p < 60; ++p) {
        int len = 1 + int(rng() % 6u);
        std::vector<uint8_t> packet(len);
        for (int i = 0; i < len; ++i) {
            packet[i] = uint8_t(rng() & 0xffu);
            expected.push_back(packet[i]);
        }
        t.src->send(packet);
    }

    int blocked = 0;
    for (int i = 0; i < 500; ++i) {
        bool ready = (rng() % 100u) < 65u;
        if (!ready) ++blocked;
        t.set_ready(ready);
        t.cycle();
    }
    t.drain(expected.size());

    check(t.rx == expected, "random: received sequence matches sent sequence");
    check(t.in_hs == int(expected.size()) && t.out_hs == int(expected.size()),
          "random: in_hs == out_hs == expected.size()");
    check(t.top.m_tvalid == 0, "random: output is idle after drain");
    if (failures == 0)
        std::printf("PASS  random: 500 cycles, %zu in / %zu out, %d blocked cycles\n",
                    expected.size(), t.rx.size(), blocked);
}

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    Verilated::traceEverOn(true);

    Bench t;
    test_passthrough(t);
    test_backpressure(t);
    test_random(t);

    if (failures == 0) {
        std::printf("ALL TESTS PASSED\n");
        return 0;
    }
    std::printf("%d FAILURE(S)\n", failures);
    return 1;
}
