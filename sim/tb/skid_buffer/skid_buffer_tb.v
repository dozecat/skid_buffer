`timescale 1ns / 1ps

// AXI4-Stream wrapper for the minimal skid_buffer DUT.
// Pack tlast into bit 0 of the data payload so it follows the same bypass/skid
// path as tdata: i_data={s_tdata,s_tlast}, o_data={m_tdata,m_tlast}.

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
        .WIDTH        ( 9 )
    ) u_dut (
        .clk          ( axis_clk ),
        .rst          ( axis_rst ),
        .i_data       ( {s_tdata, s_tlast} ),
        .i_valid      ( s_tvalid ),
        .o_ready      ( s_tready ),
        .o_data       ( {m_tdata, m_tlast} ),
        .o_valid      ( m_tvalid ),
        .i_ready      ( m_tready )
    );

    assign m_tkeep = 1'b1;
    assign m_tstrb = 1'b1;
    assign m_tid   = 8'd0;
    assign m_tdest = 1'b0;
    assign m_tuser = 1'b0;

endmodule
