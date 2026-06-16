module WaveformGenerator #
(
    parameter PHASE_WIDTH = 64,
    parameter OUTPUT_WIDTH = 14,
    parameter LUT_ADDR_BITS = 14
)
(
    input clk,
    input rst,
    input [PHASE_WIDTH-1:0] phase,
    input [7:0] waveformSelect,
    input [13:0] rawValue,
    input writeModeEnable,
    input writeEvent,
    input [13:0] inputSample,
    input [13:0] writeAddress,
    input [OUTPUT_WIDTH-1:0] slew_step_posedge,
    input [OUTPUT_WIDTH-1:0] slew_step_negedge,
    output reg [OUTPUT_WIDTH-1:0] sample
);

localparam WF_SINE = 8'd0,	WF_SQUARE = 8'd1, WF_RAMP = 8'd2, WF_TRIANGLE = 8'd3, WF_PULSE = 8'd4,	WF_NOISE = 8'd5, WF_ARBITRARY = 8'd6, WF_RAW = 8'd7;


wire [OUTPUT_WIDTH-1:0] lutSample;
reg [OUTPUT_WIDTH-1:0] squareSample = 0;
reg [OUTPUT_WIDTH-1:0] triangleSample = 0;
reg [OUTPUT_WIDTH-1:0] sawSample = 0;
reg [OUTPUT_WIDTH-1:0] rawSample = 0;

reg [OUTPUT_WIDTH-1:0] slew_step_posedge_reg = 0, slew_step_negedge_reg = 0;


//wire writeEnableBit;

//assign writeEnableBit = (waveformSelect == 8'hFF);
wire [2:0] symmetryMode;

assign symmetryMode = (waveformSelect == WF_SINE) ? 3'd4 : 3'd1;

Lut #
(
    .OUTPUT_WIDTH(OUTPUT_WIDTH),
    .ADDR_BITS(LUT_ADDR_BITS)
)
lutInstance
(
    .clk(clk),
    .phaseAccumulator(phase),
    .writeEvent(writeEvent),
    .writeData(inputSample),
    .writeAddress(writeAddress),
    .symmetryMode(symmetryMode),
    //.addr(phase[PHASE_WIDTH-1 -: LUT_ADDR_BITS]),
    .outputData(lutSample)
);


always @ (posedge clk) begin

    if(rst) begin
        //squareSample <= 0;
        triangleSample <= 0;
        sawSample <= 0;
        rawSample <= 0;
        slew_step_posedge_reg <= 0;
        slew_step_negedge_reg <= 0;
        
    end else begin
        //squareSample <= phase[PHASE_WIDTH-1] ? {OUTPUT_WIDTH{1'b1}} : {OUTPUT_WIDTH{1'b0}};
        triangleSample <= phase[PHASE_WIDTH-1] ? ~phase[PHASE_WIDTH-2 -: OUTPUT_WIDTH] : phase[PHASE_WIDTH-2 -: OUTPUT_WIDTH];
        sawSample <= phase[PHASE_WIDTH-1 -: OUTPUT_WIDTH];
        rawSample <= rawValue;
        slew_step_posedge_reg <= slew_step_posedge;
        slew_step_negedge_reg <= slew_step_negedge;
    end
end

//square slew rate limited
wire [OUTPUT_WIDTH-1:0] target;

assign target = phase[PHASE_WIDTH-1] ? {OUTPUT_WIDTH{1'b1}} : {OUTPUT_WIDTH{1'b0}};

//////////////////////////////////////////////////////////////
// Waveform mux
//////////////////////////////////////////////////////////////
wire [13:0] sincCorrectedLutSample;
wire [13:0] squareSample_w;
always @(posedge clk) begin
    if(rst)
        sample <= 0;
    else if(writeModeEnable)
        sample <= writeAddress;
    else begin
        case(waveformSelect)
            WF_SINE:
                sample <= lutSample;
            WF_SQUARE:
                sample <= squareSample_w;
            WF_TRIANGLE:
                sample <= triangleSample;
            WF_RAMP:
                sample <= sawSample;
            WF_ARBITRARY:
                sample <= lutSample;
            WF_RAW:
                sample <= rawSample;
            default:
                sample <= 0;
        endcase
    end
end

slew_rate_square_gen squareGenerator(
    .clk(clk),
    .rst(rst),
    .phase(phase),
    .slew_rate_pos(slew_step_posedge_reg),
    .slew_rate_neg(slew_step_negedge_reg),
    .current_out(squareSample_w)
);
    

endmodule