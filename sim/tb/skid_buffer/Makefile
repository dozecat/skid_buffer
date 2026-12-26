# cd sim/tb/skid_buffer && make
VERILATOR ?= verilator
TOP = skid_buffer
DUT = ../../../rtl/skid_buffer.v
SRC = skid_buffer_test.cpp

VFLAGS = --language 1364-2005 --trace --no-trace-params \
         --x-assign unique --x-initial unique -Wno-fatal

.PHONY: all sim lint clean
all: sim

sim:
	$(VERILATOR) $(VFLAGS) --cc --exe --build -j 4 --top-module $(TOP) \
		$(DUT) $(SRC) -CFLAGS "-std=c++17" -Mdir obj_dir
	./obj_dir/V$(TOP)

lint:
	$(VERILATOR) --lint-only --language 1364-2005 $(DUT) --top-module $(TOP) -Wno-fatal

clean:
	rm -rf obj_dir waveform.vcd
