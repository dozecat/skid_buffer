# cd sim/tb/skid_buffer && make
VERILATOR ?= verilator
TOP = skid_buffer_tb
DUT = ../../../rtl/skid_buffer.v
TB = skid_buffer_tb.v
SRC = skid_buffer_test.cpp
BFM = $(abspath ../../bfm)

VFLAGS = --language 1364-2005 --trace --no-trace-params \
         --x-assign unique --x-initial unique -Wno-fatal

.PHONY: all sim lint clean
all: sim

sim:
	$(VERILATOR) $(VFLAGS) --cc --exe --build -j 4 --top-module $(TOP) \
		$(DUT) $(TB) $(SRC) -CFLAGS "-std=c++17 -I$(BFM) -I$(BFM)/axis" -Mdir obj_dir
	./obj_dir/V$(TOP)

lint:
	$(VERILATOR) --lint-only --language 1364-2005 $(DUT) $(TB) --top-module $(TOP) -Wno-fatal

clean:
	rm -rf obj_dir waveform.vcd
