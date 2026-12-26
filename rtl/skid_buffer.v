`timescale 1ns / 1ps

// Single-entry fall-through skid buffer for a valid/ready interface.
//
//   ready_reg = 1 : BYPASS  -> s_ready=1, m_data=s_data,  m_valid=s_valid
//   ready_reg = 0 : SKID    -> s_ready=0, m_data=data_reg, m_valid=1
//
// ready_reg must reset to 1. If it reset to 0, m_valid would be 1 while
// data_reg has never captured valid data.

module skid_buffer #(
    parameter WIDTH = 8
) (
    input  wire             clk,
    input  wire             rst,          // synchronous, active high

    input  wire [WIDTH-1:0] s_data,
    input  wire             s_valid,
    output wire             s_ready,

    output wire [WIDTH-1:0] m_data,
    output wire             m_valid,
    input  wire             m_ready
);
    reg             ready_reg;
    reg [WIDTH-1:0] data_reg;

    assign s_ready = ready_reg;
    assign m_data  = ready_reg ? s_data : data_reg;
    assign m_valid = s_valid || ~ready_reg;

    always @(posedge clk) begin
        if (rst) begin
            ready_reg <= 1'b1;              // reset into BYPASS
            data_reg  <= {WIDTH{1'b0}};
        end else begin
            if (ready_reg)
                data_reg <= s_data;         // sample while in BYPASS

            // CE = m_valid (the o_valid in the video). Do not use s_valid:
            // with a bubble in the SKID state, s_valid=0 would freeze
            // ready_reg at 0 forever.
            if (m_valid)
                ready_reg <= m_ready;
        end
    end

endmodule
