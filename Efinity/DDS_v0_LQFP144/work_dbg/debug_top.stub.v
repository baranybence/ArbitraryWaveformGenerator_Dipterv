
module edb_top (bscan_CAPTURE, bscan_DRCK, bscan_RESET, bscan_RUNTEST, 
            bscan_SEL, bscan_SHIFT, bscan_TCK, bscan_TDI, bscan_TMS, 
            bscan_UPDATE, bscan_TDO, la0_clk, la0_probe0, la0_probe1, 
            la0_probe2, la1_clk, la1_probe0, la1_probe1, la1_probe2, 
            la1_probe3, la1_probe4, la1_probe5, la1_probe6, la1_probe7, 
            la1_probe8);
    input bscan_CAPTURE;
    input bscan_DRCK;
    input bscan_RESET;
    input bscan_RUNTEST;
    input bscan_SEL;
    input bscan_SHIFT;
    input bscan_TCK;
    input bscan_TDI;
    input bscan_TMS;
    input bscan_UPDATE;
    output bscan_TDO;
    input la0_clk;
    input [2:0]la0_probe0;
    input [13:0]la0_probe1;
    input [13:0]la0_probe2;
    input la1_clk;
    input [13:0]la1_probe0;
    input [13:0]la1_probe1;
    input [13:0]la1_probe2;
    input [13:0]la1_probe3;
    input [13:0]la1_probe4;
    input [13:0]la1_probe5;
    input [13:0]la1_probe6;
    input [13:0]la1_probe7;
    input [13:0]la1_probe8;
    
endmodule






















































































































































































































































