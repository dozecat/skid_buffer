// Self-checking testbench for rtl/skid_buffer.v
#include "Vskid_buffer.h"
#include "verilated.h"
#include "verilated_vcd_c.h"

#include <cstdint>
#include <cstdio>
#include <deque>
#include <random>
#include <string>

static int failures = 0;

static void check(bool ok, const std::string &what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what.c_str());
        ++failures;
    }
}

struct Step {
    bool in_hs;
    bool out_hs;
    unsigned char out_data;
};

struct Test {
    Vskid_buffer dut;
    VerilatedVcdC vcd;
    unsigned long long time = 0;
    std::deque<unsigned> expected;
    int sent = 0;
    int recv = 0;

    Test() {
        dut.clk = 0;
        dut.rst = 0;
        dut.i_valid = 0;
        dut.i_data = 0;
        dut.i_ready = 0;
        dut.eval();
        dut.trace(&vcd, 99);
        vcd.open("waveform.vcd");
    }

    ~Test() { vcd.close(); }

    void tick() {
        dut.clk = 1;
        dut.eval();
        dut.clk = 0;
        dut.eval();
        vcd.dump(++time);
    }

    void reset(int cycles = 3) {
        dut.rst = 1;
        dut.i_valid = 0;
        dut.i_data = 0;
        dut.i_ready = 0;
        dut.eval();
        for (int i = 0; i < cycles; ++i) tick();
        dut.rst = 0;
        dut.eval();
        expected.clear();
        sent = recv = 0;
        check(dut.o_ready == 1 && dut.o_valid == 0,
              "after reset: o_ready=1 and o_valid=0");
    }

    Step step(bool i_valid, unsigned i_data, bool i_ready) {
        dut.i_valid = i_valid;
        dut.i_data = i_data & 0xff;
        dut.i_ready = i_ready;
        dut.eval();

        Step st{};
        st.in_hs = dut.i_valid && dut.o_ready;
        st.out_hs = dut.o_valid && dut.i_ready;
        st.out_data = static_cast<unsigned char>(dut.o_data);

        if (st.in_hs) {
            expected.push_back(i_data & 0xff);
            ++sent;
        }
        if (dut.o_valid && expected.empty())
            check(false, "o_valid with no outstanding beat (false valid)");
        if (st.out_hs) {
            if (expected.empty()) {
                check(false, "output handshake with empty scoreboard");
            } else {
                check(expected.front() == st.out_data,
                      "output data matches accepted input order");
                expected.pop_front();
            }
            ++recv;
        }
        tick();
        return st;
    }
};

static void test_passthrough(Test &t) {
    t.reset();
    for (unsigned i = 0; i < 4; ++i) {
        Step s = t.step(true, 0x10 + i, true);
        check(s.in_hs && s.out_hs && s.out_data == 0x10 + i,
              "pass-through beat transfers in the same cycle");
    }
    Step tail = t.step(false, 0, true);
    check(!tail.in_hs && !tail.out_hs, "idle cycle has no handshake");
    check(t.sent == 4 && t.recv == 4 && t.expected.empty(),
          "pass-through: 4 in / 4 out");
    if (failures == 0) std::printf("PASS  pass-through: 4 in / 4 out\n");
}

static void test_backpressure(Test &t) {
    t.reset();

    // Downstream stalls: the bypass state still accepts exactly one beat.
    Step a = t.step(true, 0xA5, false);
    check(a.in_hs && !a.out_hs, "accept one beat while i_ready is low");
    check(t.dut.o_ready == 0 && t.dut.o_valid == 1 && t.dut.o_data == 0xA5,
          "SKID state holds the beat");

    // Hold for two more cycles: no new input, output stays stable.
    for (int i = 0; i < 2; ++i) {
        Step s = t.step(false, 0, false);
        check(!s.in_hs && !s.out_hs, "no transfer while downstream is stalled");
        check(t.dut.o_valid == 1 && t.dut.o_data == 0xA5,
              "stored beat remains stable");
    }

    // Release with i_valid=0 (a bubble). This is the CE=o_valid recovery case.
    Step b = t.step(false, 0, true);
    check(!b.in_hs && b.out_hs && b.out_data == 0xA5,
          "stored beat is delivered when i_ready returns");
    check(t.dut.o_ready == 1 && t.dut.o_valid == 0,
          "bubble release returns to BYPASS");

    Step c = t.step(true, 0x5A, true);
    check(c.in_hs && c.out_hs && c.out_data == 0x5A,
          "new beat flows after recovery");
    check(t.sent == 2 && t.recv == 2 && t.expected.empty(),
          "backpressure: 2 in / 2 out");
    if (failures == 0) std::printf("PASS  backpressure + bubble recovery\n");
}

static void test_random(Test &t) {
    t.reset();
    std::mt19937 rng(0xC0FFEEu);
    int pending = -1;
    unsigned next = 1;
    int blocked_cycles = 0;

    for (int n = 0; n < 500; ++n) {
        if (pending < 0 && (rng() & 3u) != 0) pending = int(next++ & 0xff);
        bool i_valid = (pending >= 0);
        bool i_ready = (rng() % 100u) < 65u;
        if (!i_ready) ++blocked_cycles;

        Step s = t.step(i_valid, i_valid ? unsigned(pending) : 0u, i_ready);
        if (s.in_hs) pending = -1;
    }

    int guard = 0;
    while ((pending >= 0 || !t.expected.empty() || t.dut.o_valid) && guard++ < 1000) {
        bool i_valid = (pending >= 0);
        Step s = t.step(i_valid, i_valid ? unsigned(pending) : 0u, true);
        if (s.in_hs) pending = -1;
    }

    check(pending < 0 && t.expected.empty() && t.dut.o_valid == 0,
          "random test drained completely");
    check(t.sent == t.recv, "random: sent == received");
    if (failures == 0)
        std::printf("PASS  random: 500 cycles, %d in / %d out, %d blocked cycles\n",
                    t.sent, t.recv, blocked_cycles);
}

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    Verilated::traceEverOn(true);

    Test t;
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
