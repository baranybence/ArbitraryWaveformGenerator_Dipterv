module Lut #
(
    parameter OUTPUT_WIDTH = 14, //TODO use parameters
    parameter ADDR_BITS = 14
)
(
    input clk,
    input [63:0] phaseAccumulator,
    input writeEvent,
    input [13:0] writeData,
    input [13:0] writeAddress,
    input [2:0] symmetryMode,
    output reg [13:0] outputData
);


//inspiration from: https://www.fpga4fun.com/DDS2.html

reg [15:0] address;

wire [13:0] w_sine_1sym;
reg [13:0] sine_1sym;
wire [13:0] sine_2sym;

reg writeEvent_delay1, writeEvent_delay2;
reg [13:0] writeData_delay1, writeData_delay2;


reg [13:0] memAddress;


always @(posedge clk) begin
    
    if(writeEvent)
        address <= {2'b00, writeAddress};
    else if(symmetryMode == 3'd1) //no symmetry
        address <= {2'b00, phaseAccumulator[63:50]};
    else if (symmetryMode == 3'd4) //quarter wave symmetry
        address <= phaseAccumulator[63:48];
    
    memAddress <= address[14] ? ~address[13:0] : address[13:0];
    
    writeEvent_delay1 <= writeEvent;
    writeEvent_delay2 <= writeEvent_delay1;
    
    writeData_delay1 <= writeData;
    writeData_delay2 <= writeData_delay1;
end


SinglePortRam14_14 LUT1(
    .we(writeEvent_delay2),
    .addr(memAddress),
    .wdata_a(writeData_delay2),
    .rdata_a(w_sine_1sym),
    .clk(clk)
);

reg readAddressMSB_delay1; //delay 1 cycle because bram read is delayed with 1 cycle
reg readAddressMSB_delay2; //delay 1 cycle because sine_1sym is delayed with 1 cylce
reg readAddressMSB_delay3; //delay 1 cycle because memAddress is delayed with 1 cycle
reg readAddressMSB_delay4; //delay 1 cycle because of input registering


always @(posedge clk) begin
    sine_1sym <= w_sine_1sym;
    readAddressMSB_delay1 <= address[15];
    readAddressMSB_delay2 <= readAddressMSB_delay1;
    readAddressMSB_delay3 <= readAddressMSB_delay2;
    readAddressMSB_delay4 <= readAddressMSB_delay3;
end
//TODO check correctness
assign sine_2sym = readAddressMSB_delay4 ? {1'b0,-sine_1sym} : {1'b1,sine_1sym};  // second symmetry

always @(posedge clk) begin
    outputData <= sine_2sym;
end

endmodule