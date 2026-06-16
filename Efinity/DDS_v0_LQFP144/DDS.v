module DDS_Channel #
(
    parameter PHASE_WIDTH = 64,
    parameter OUTPUT_WIDTH = 14,
    parameter LUT_ADDR_BITS = 14
)
(
    input clk,
    input rst,

    input sync,

    input [PHASE_WIDTH-1:0] FTW,
    input [PHASE_WIDTH-1:0] phaseOffset,

    input [7:0] waveformSelect,

    input signed [15:0] amplitude,
    input signed [15:0] dcOffset,
    input [13:0] rawValue,
    
    input [15:0] syncMode,
    
    input writeModeEnable,
    input writeEvent,
    input [13:0] inputSample,
    input [13:0] writeAddress,
    
    input [OUTPUT_WIDTH-1:0] slew_step_posedge,
    input [OUTPUT_WIDTH-1:0] slew_step_negedge,
    
    output reg [OUTPUT_WIDTH-1:0] dacData,
    output reg syncOut
);

//////////////////////////////////////////////////////////////
// Phase accumulator, phase offset
//////////////////////////////////////////////////////////////

reg [PHASE_WIDTH-1:0] phaseAcc = 0;
reg [PHASE_WIDTH-1:0] phase = 0;

reg [13:0] rawValueReg = 0;
reg [PHASE_WIDTH-1:0] FTW_reg = 0;

always @(posedge clk)
begin
    if(rst) begin
        phaseAcc <= 0;
        phase <= 0;
        dacData <= 0;
        rawValueReg <= 0;
        FTW_reg <= 0;

    end else if(sync) begin
        phaseAcc <= 0;
 

    end else begin
        phaseAcc <= phaseAcc + FTW_reg;
        phase <= phaseAcc + phaseOffset;
        dacData <= rawWave;
        rawValueReg <= rawValue;
        FTW_reg <= FTW;
    end
end


//////////////////////////////////////////////////////////////
// Raw waveform
//////////////////////////////////////////////////////////////

wire [OUTPUT_WIDTH-1:0] rawWave;

WaveformGenerator #
(
    .PHASE_WIDTH(PHASE_WIDTH),
    .OUTPUT_WIDTH(OUTPUT_WIDTH),
    .LUT_ADDR_BITS(LUT_ADDR_BITS)
)
waveGen
(
    .clk(clk),
    .rst(rst),
    .phase(phase),
    .waveformSelect(waveformSelect),
    .rawValue(rawValueReg),
    .writeModeEnable(writeModeEnable),
    .writeEvent(writeEvent),
    .inputSample(inputSample),
    .writeAddress(writeAddress),
    .slew_step_posedge(slew_step_posedge),
    .slew_step_negedge(slew_step_negedge),
    .sample(rawWave)
);

//////////////////////////////////////////////////////////////
// Amplitude scaling
//////////////////////////////////////////////////////////////

//wire signed [31:0] scaledWave;
//assign scaledWave = rawWave * amplitude;

//////////////////////////////////////////////////////////////
// Final output
//////////////////////////////////////////////////////////////

//wire signed [31:0] shiftedWave;

//assign shiftedWave = (scaledWave >>> 15) + dcOffset;

    
//assign dacData = shiftedWave[OUTPUT_WIDTH-1:0];

endmodule

