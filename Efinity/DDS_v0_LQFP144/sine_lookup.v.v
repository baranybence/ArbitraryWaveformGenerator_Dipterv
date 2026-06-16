module sine_lookup(
    input clk,
    output reg [13:0] outputData,
    input [11:0] amplitudeModulation,
    input [33:0] frequencyIn, // Q24.10
    input writeEnableBit,
    input [63:0] FTW,
    input [63:0] phaseWord
);


//https://www.fpga4fun.com/DDS2.html
reg [33:0] frequency = 0;
reg [15:0] readAddress;
reg [63:0] phaseAccumulator = 1'b0;
reg [63:0] dPhase = 0; //24+10+18+14-10-14 = 42

wire [13:0] w_sine_1sym;
reg [13:0] sine_1sym;
wire [13:0] sine_2sym;

reg [13:0] outputBuffer;
reg [25:0] outputBuffer1;


reg [13:0] memReadAddress;

reg [13:0] writeData;
reg writeEnableBitReg = 0;

always @(posedge clk)
begin
    dPhase <= FTW;
   
    phaseAccumulator <= phaseAccumulator + dPhase;
    readAddress <= phaseAccumulator[63:48];
    
    memReadAddress <= readAddress[14] ? ~readAddress[13:0] : readAddress[13:0];
end


SinglePortRam14_14 LUT1(
    .we(writeEnableBitReg),
    .addr(memReadAddress),
    .wdata_a(writeData),
    .rdata_a(w_sine_1sym),
    .clk(clk)
);

reg readAddressMSB_delay1; //delay 1 cycle because bram read is delayed with 1 cycle
reg readAddressMSB_delay2; //delay 1 cycle because sine_1sym is delayed with 1 cylce
reg readAddressMSB_delay3; //delay 1 cycle because memReadAddress is delayed with 1 cycle

always @(posedge clk)
begin
    writeData <= amplitudeModulation;
    writeEnableBitReg <= writeEnableBit;
end
always @(posedge clk)
begin
    sine_1sym <= w_sine_1sym;
    readAddressMSB_delay1 <= readAddress[15];
    readAddressMSB_delay2 <= readAddressMSB_delay1;
    readAddressMSB_delay3 <= readAddressMSB_delay2;
end

assign sine_2sym = readAddressMSB_delay3 ? {1'b0,-sine_1sym} : {1'b1,sine_1sym};  // second symmetry

always @(posedge clk)
begin
    outputBuffer <= sine_2sym;
    //outputBuffer1 <= outputBuffer * amplitudeModulation;
    //outputData <= outputBuffer1[25:12];
    outputData <= outputBuffer;
end

endmodule