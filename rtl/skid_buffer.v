`timescale 1ns / 1ps

// Single-entry fall-through skid buffer for a valid/ready interface.
//
//   ready_reg = 1 : BYPASS  -> o_ready=1, o_data=i_data,  o_valid=i_valid
//   ready_reg = 0 : SKID    -> o_ready=0, o_data=data_reg, o_valid=1
//
// Port names follow the video: i_ready is the downstream ready input and
// o_ready is the ready output to the upstream (opposite direction to data).
//
// ready_reg must reset to 1. If it reset to 0, o_valid would be 1 while
// data_reg has never captured valid data.

module skid_buffer #(
    parameter WIDTH = 8
) (
    input  wire             clk,
    input  wire             rst,          // synchronous, active high

    input  wire [WIDTH-1:0] i_data,
    input  wire             i_valid,
    output wire             o_ready,

    output wire [WIDTH-1:0] o_data,
    output wire             o_valid,
    input  wire             i_ready
);
    reg             ready_reg;
    reg [WIDTH-1:0] data_reg;

    assign o_ready = ready_reg;
    assign o_data  = ready_reg ? i_data : data_reg;
    assign o_valid = i_valid || ~ready_reg;

    always @(posedge clk) begin
        if (rst) begin
            ready_reg <= 1'b1;              // reset into BYPASS
            data_reg  <= {WIDTH{1'b0}};
        end else begin
            if (ready_reg)
                data_reg <= i_data;         // sample while in BYPASS

            // CE = o_valid. Do not use i_valid:
            // with a bubble in the SKID state, i_valid=0 would freeze
            // ready_reg at 0 forever.
            if (o_valid)
                ready_reg <= i_ready;
        end
    end

endmodule
