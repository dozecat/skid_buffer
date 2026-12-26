`timescale 1ns / 1ps

// AXI4-Stream wrapper for the minimal skid_buffer DUT.
// The DUT only carries tdata/tvalid/tready. A small tlast register follows the
// same bypass/skid state so the end of a packet is still correct after a stall.

module skid_buffer_tb (
    input  wire       axis_clk,
    input  wire       axis_rst,

    input  wire [7:0] s_tdata,
    /* verilator lint_off UNUSEDSIGNAL */
    // Sidebands are intentionally unused: this demo only models data/valid/ready.
    input  wire       s_tkeep,
    input  wire       s_tstrb,
    input  wire [7:0] s_tid,
    input  wire       s_tdest,
    input  wire       s_tuser,
    input  wire       s_tlast,
    /* verilator lint_on UNUSEDSIGNAL */
    input  wire       s_tvalid,
    output wire       s_tready,

    output wire [7:0] m_tdata,
    output wire       m_tkeep,
    output wire       m_tstrb,
    output wire [7:0] m_tid,
    output wire       m_tdest,
    output wire       m_tuser,
    output wire       m_tlast,
    output wire       m_tvalid,
    input  wire       m_tready
);
    skid_buffer
    #(
        .WIDTH        ( 8 )
    ) u_dut (
        .clk          ( axis_clk ),
        .rst          ( axis_rst ),
        .i_data       ( s_tdata ),
        .i_valid      ( s_tvalid ),
        .o_ready      ( s_tready ),
        .o_data       ( m_tdata ),
        .o_valid      ( m_tvalid ),
        .i_ready      ( m_tready )
    );

    // tlast follows the same data path: bypass when o_ready=1, stored when 0.
    reg tlast_skid;
    always @(posedge axis_clk) begin
        if (axis_rst)
            tlast_skid <= 1'b0;
        else if (s_tready)
            tlast_skid <= s_tlast;
    end

    assign m_tlast = s_tready ? s_tlast : tlast_skid;

    assign m_tkeep = 1'b1;
    assign m_tstrb = 1'b1;
    assign m_tid   = 8'd0;
    assign m_tdest = 1'b0;
    assign m_tuser = 1'b0;

endmodule
