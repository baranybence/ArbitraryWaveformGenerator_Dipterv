module DDS_v0_Top(
    output outPin2,
    output [1:0] outPin,
    output [13:0] DAC_A,
    output [13:0] DAC_B,
    output CLK_AB,
    input [15:0] a_modulatingSignal,
    input PLL_BR0_LOCKED,
    output PLL_BR0_RSTN,
    input PLL_BR0_CLKOUT0,
    input PLL_BR0_CLKOUT1,
    input PLL_TR0_CLKOUT0,
    output PLL_TR0_RSTN,
    input PLL_TR0_LOCKED,
    input CTRL0,
    input CLK0,
    output [6:0] LED,
    output outputEnableA,
    output outputEnableB,
    output [7:0] RELAY_A_OUT,
    output [7:0] RELAY_A_OE,
    output [7:0] RELAY_B_OUT,
    output [7:0] RELAY_B_OE,
    output RELAY_A_Enable_N,
    output RELAY_B_Enable_N,
    input SCLK,
    input SS_N,
    input MOSI,
    output MISO
    );
    


assign RELAY_A_Enable_N = RELAY_A_Enable_N_REG;
assign RELAY_B_Enable_N = RELAY_B_Enable_N_REG;
reg RELAY_A_Enable_N_REG = 1, RELAY_B_Enable_N_REG = 1;

assign RELAY_A_OE = RELAY_A_OE_reg;
assign RELAY_B_OE = RELAY_B_OE_reg;
reg [7:0] RELAY_A_OE_reg = 8'h00, RELAY_B_OE_reg = 8'h00;


reg clk = 0;
reg [13:0] DAC_OUT_A = 0;
reg [13:0] DAC_OUT_B = 0;

wire [13:0] DAC_OUT_Aw, DAC_OUT_Bw;

assign DAC_A = DAC_OUT_A;
assign DAC_B = DAC_OUT_B;
//assign CLK_AB = PLL_BR0_CLKOUT0;

reg [11:0] modulatingSignal = 1000;
reg [3:0] modulationType = 0;
reg [3:0] temp;
reg temp2;

reg [23:0] cntr = 100000;
reg [23:0] cntr2 = 100000;

wire [13:0] ramOut;


reg writeEnableBit;

wire ro_clk;
    
    
    

reg [7:0] rst_cnt = 0;
reg rst_n = 0;   // active LOW reset (common convention)

always @(posedge PLL_BR0_CLKOUT0) begin
    if (!PLL_BR0_LOCKED) begin
        // PLL not stable → force reset
        rst_cnt <= 0;
        rst_n   <= 0;
    end else begin
        if (rst_cnt != 8'hFF) begin
            rst_cnt <= rst_cnt + 1;
            rst_n   <= 0;
        end else begin
            rst_n   <= 1;  // release reset AFTER delay
        end
    end
end

wire [63:0] FTW_A, FTW_B;
reg [63:0] FTW_A1 = 0, FTW_A2 = 0, FTW_B1 = 0, FTW_B2 = 0;

wire [63:0] phaseWord_A, phaseWord_B;
reg [63:0]phaseWord_A1 = 0, phaseWord_A2 = 0, phaseWord_B1 = 0, phaseWord_B2 = 0;

wire [7:0] waveformType_A, waveformType_B;
wire [13:0] raw_A, raw_B;


wire cmdReady;
    
//assign LED[6] = PLL_BR0_LOCKED;
//assign LED[5] = globalReset;
//assign PLL_BR0_RSTN = rst_n;
assign PLL_BR0_RSTN = ~globalReset;
//assign PLL_BR0_RSTN = 1'b1;
assign PLL_TR0_RSTN = 1'b1;

reg [1:0] blinkyLEDs = 2'b01;
assign LED[6:5] = blinkyLEDs;

always @ (posedge PLL_BR0_CLKOUT1) begin
    blinkyLEDs[0] <= blinkyLEDs[1];
    blinkyLEDs[1] <= blinkyLEDs[0];
end


reg [2:0] outLED = 3'b111;

reg [31:0] counter = 0;


//assign PLL_BR0_RSTN = CTRL0; 
reg CTRL0_reg = 0;
reg globalReset = 0;
always @ (posedge CLK0) begin
    CTRL0_reg <= CTRL0;
    globalReset <= CTRL0_reg;
end


reg [2:0] syncToggle = 0;
reg phaseSyncEvent = 0;

reg [2:0] waveFormWriteToggle = 0;
reg waveFormWriteEvent = 0;

always @(posedge PLL_BR0_CLKOUT0) begin
    if(globalReset) begin
        phaseSyncEvent <= 0;
        waveFormWriteEvent <= 0;
    end
    else begin
        syncToggle <= {syncToggle[1:0], syncToggle_w};
        if(syncToggle[2] ^ syncToggle[1]) begin
            phaseSyncEvent <= 1'b1;
        end else begin
            phaseSyncEvent <= 1'b0;
        end
        
        waveFormWriteToggle <= {waveFormWriteToggle[1:0], waveFormWriteToggle_w};
        if(waveFormWriteToggle[2] ^ waveFormWriteToggle[1]) begin
            waveFormWriteEvent <= 1'b1;
        end else begin
            waveFormWriteEvent <= 1'b0;
        end
        
    end

       
end

wire syncOutA_w, syncOutB_w;
wire [13:0] slew_step_posedge, slew_step_negedge;
wire syncToggle_w, waveFormWriteEnableA, waveFormWriteEnableB, waveFormWriteToggle_w;
wire [15:0] waveFormDataCounter;
wire [13:0] waveFormData;
wire [1:0] syncOutChannel;
wire [15:0] syncOutMode;

DDS_Channel ddsA
(
    .clk(PLL_BR0_CLKOUT0),
    .rst(globalReset),
    .sync(phaseSyncEvent),

    .FTW(FTW_A2),
    .phaseOffset(phaseWord_A2),

    .waveformSelect(waveformType_A),

    .amplitude(16'd32767),
    .dcOffset(16'd0),
    .rawValue(raw_A),
    
    .syncMode(syncOutMode),
    .syncOut(syncOutA_w), 
    .writeModeEnable(waveFormWriteEnableA),
    .writeEvent(waveFormWriteEvent),
    .inputSample(waveFormData),
    .writeAddress(waveFormDataCounter),
    
    .slew_step_posedge(slew_step_posedge),
    .slew_step_negedge(slew_step_negedge),

    .dacData(DAC_OUT_Aw)
);

DDS_Channel ddsB
(
    .clk(PLL_BR0_CLKOUT0),
    .rst(globalReset),
    .sync(phaseSyncEvent),

    .FTW(FTW_B2),
    .phaseOffset(phaseWord_B2),

    .waveformSelect(waveformType_B),

    .amplitude(16'd32767),
    .dcOffset(16'd0),
    .rawValue(raw_B),
    
    .syncMode(syncOutMode),
    .syncOut(syncOutB_w), 
    .writeModeEnable(waveFormWriteEnableB),
    .writeEvent(waveFormWriteEvent),
    .inputSample(waveFormData),
    .writeAddress(waveFormDataCounter),

    .slew_step_posedge(slew_step_posedge),
    .slew_step_negedge(slew_step_negedge),
    
    .dacData(DAC_OUT_Bw)
);

        
   always @(posedge PLL_BR0_CLKOUT0) begin
        DAC_OUT_A <= ~DAC_OUT_Aw;
        DAC_OUT_B <= DAC_OUT_Bw; //channel B polarity is inverted because of layout on PCB 
    end
    
    reg fifoResetBusy__SCLK, fifoResetBusyTemp__SCLK, fifoResetBusy__SYSCLK, fifoResetBusyTemp__SYSCLK;
    wire fifoResetBusy_W;
    always @ (posedge  PLL_BR0_CLKOUT0)
    begin
        fifoResetBusyTemp__SYSCLK <= fifoResetBusy_W;
        fifoResetBusy__SYSCLK <= fifoResetBusyTemp__SYSCLK;
    end
    
    always @ (posedge SCLK)
    begin
        fifoResetBusyTemp__SCLK <= fifoResetBusy_W;
        fifoResetBusy__SCLK <= fifoResetBusyTemp__SCLK;
    end
        

    wire commandInterpreterReady;
    wire spiFifoEmpty;
    wire [7:0] spiReceivedData;
    wire spiReceiveReady;
    

    
wire byte_toggle;
    
    SPI_Slave spiSlave(
    .sclk(SCLK),
    .MOSI(MOSI),
    .MISO(MISO),
    .SS_N(SS_N),
    .reset(globalReset),
    .dataReceived(spiReceivedData),
    .dataToBeSent(8'b0),
    .receiveReady(spiReceiveReady),
    .fifo_full(1'b1),
    .fifoResetDone(~fifoResetBusy__SCLK),
    .byte_toggle(byte_toggle)
    );
    
reg [2:0] sync = 0;
reg [7:0] spiReceivedData_s = 0;
wire byte_event = sync[2] ^ sync[1];
reg byte_event_s = 0;

always @(posedge PLL_BR0_CLKOUT1) begin
    //if(quarterSpeedClkEn) begin
        sync <= {sync[1:0], byte_toggle};
        if(sync[2] ^ sync[1]) begin
            byte_event_s <= 1'b1;
            spiReceivedData_s <= spiReceivedData;
        end else
            byte_event_s <= 1'b0;
    //end
       
end



reg [6:0] LEDs = 0;
always @ (posedge PLL_BR0_CLKOUT0) begin
    if(globalReset)
        LEDs[4:0] <= 0;
    else if(byte_event)
        LEDs[4:0] <= spiReceivedData[5:0];

end
    

assign LED[4:0] = LEDs[4:0];

//assign LED[4:0] = spiReceivedData [4:0];
    
 
wire relaysEnable;
reg quarterSpeedClkEn = 0;
reg [1:0] dividerCounter = 0;

always @ (posedge PLL_BR0_CLKOUT0) begin
    if(globalReset) begin
        dividerCounter <= 0;
        quarterSpeedClkEn <= 0;
    end else if(dividerCounter == 2'd3) begin
        dividerCounter <= 0;
        quarterSpeedClkEn <= 1;
    end else begin
        dividerCounter <= dividerCounter + 1;
        quarterSpeedClkEn <= 0;
    end
end


CmdInterPreterController cmdInterPreterController(
	.clk(PLL_BR0_CLKOUT1),
    .en(quarterSpeedClkEn),
	.inputDataValid(byte_event_s),
	.inputData(spiReceivedData_s),
	.reset(globalReset),
	.FTW_A(FTW_A),
	.FTW_B(FTW_B),
	.phaseWord_A(phaseWord_A),
	.phaseWord_B(phaseWord_B),
    .syncToggle(syncToggle_w),
    .syncOutChannel(syncOutChannel),
    .syncOutMode(syncOutMode),
    .waveFormWriteEnableA(waveFormWriteEnableA),
    .waveFormWriteEnableB(waveFormWriteEnableB),
    .waveFormWriteToggle(waveFormWriteToggle_w),
    .waveFormDataCounter(waveFormDataCounter),
    .waveFormData(waveFormData),
	.rdy(cmdReady),
    .outputEnableA(outputEnableA),
    .outputEnableB(outputEnableB),
    .waveformType_A(waveformType_A),
    .waveformType_B(waveformType_B),
    .relaysA(RELAY_A_OUT),
    .relaysB(RELAY_B_OUT),
    .relaysEnable(relaysEnable),
    .raw_A(raw_A),
    .raw_B(raw_B),
    .slew_step_posedge(slew_step_posedge),
    .slew_step_negedge(slew_step_negedge),
	.debug()
    );

always @ (posedge PLL_BR0_CLKOUT0) begin
    FTW_A1 <= FTW_A;
    FTW_A2 <= FTW_A1;
    FTW_B1 <= FTW_B;
    FTW_B2 <= FTW_B1;
    phaseWord_A1 <= phaseWord_A;
    phaseWord_A2 <= phaseWord_A1;
    phaseWord_B1 <= phaseWord_B;
    phaseWord_B2 <= phaseWord_B1;
    end

always @ (posedge PLL_BR0_CLKOUT1)   
    if(globalReset) begin
        RELAY_A_Enable_N_REG <= 1;
        RELAY_B_Enable_N_REG <= 1;
        RELAY_A_OE_reg <= 0;
        RELAY_B_OE_reg <= 0;

    end else begin
        if(relaysEnable) begin
            RELAY_A_Enable_N_REG <= 0;
            RELAY_B_Enable_N_REG <= 0;
            RELAY_A_OE_reg <= 8'hFF;
            RELAY_B_OE_reg <= 8'hFF;
        end else begin
            RELAY_A_Enable_N_REG <= 1;
            RELAY_B_Enable_N_REG <= 1;
            RELAY_A_OE_reg <= 0;
            RELAY_B_OE_reg <= 0;
        end
    end
endmodule