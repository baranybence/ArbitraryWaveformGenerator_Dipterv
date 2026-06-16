module CmdInterPreterController(
	input clk,
    input en,
	input inputDataValid,
	input [7:0] inputData,
	input reset,
	output reg [63:0] FTW_A,
	output reg [63:0] FTW_B,
	output reg [63:0] phaseWord_A,
	output reg [63:0] phaseWord_B,
	output reg syncToggle,
    output reg [1:0] syncOutChannel,
    output reg [15:0] syncOutMode,
    output reg waveFormWriteEnableA,
    output reg waveFormWriteEnableB,
    output reg waveFormWriteToggle,
    output reg [15:0] waveFormDataCounter,
    output reg [13:0] waveFormData,
    output reg [7:0] relaysA,
    output reg [7:0] relaysB,
    output reg relaysEnable,
    output reg outputEnableA,
    output reg outputEnableB,
    output reg [7:0] waveformType_A,
    output reg [7:0] waveformType_B,
    output reg [13:0] raw_A,
    output reg [13:0] raw_B,
	output rdy,
    output reg [13:0] slew_step_posedge,
    output reg [13:0] slew_step_negedge,
	output [7:0] debug
    );
	 
	
	
	reg [3:0] input_number;
	wire isStartCharacter;

	reg [63:0] FTW_A_inside = 0;
	reg [63:0] FTW_B_inside = 0;
	reg [63:0] phaseWord_A_inside = 0;
	reg [63:0] phaseWord_B_inside = 0;
    reg [7:0] waveformType_A_inside = 0;
    reg [7:0] waveformType_B_inside = 0;
    reg [13:0] raw_A_inside = 0;
    reg [13:0] raw_B_inside = 0;
    reg syncToggle_inside = 0;
    reg [1:0] syncOutChannel_inside = 0;
    reg [15:0] syncOutMode_inside = 0;
    reg [13:0] slew_step_posedge_inside = 0, slew_step_negedge_inside = 0;
    
    reg [1:0] waveformBeingUpdatedInternal = 2; //0 for chA, 1 for chB, 2 for neutral
    
	reg [7:0] startCharacter;
	reg [7:0] commandId;
	reg [15:0] length;
	reg [15:0] payloadCounter;
    reg [2:0] CrcCounter;
	reg [7:0] CRCval;

	reg  [31:0] crcCalc;
	reg  [31:0] crcRec;
	wire [31:0] crcCalc_next;
	reg crcOk;

	reg [7:0] relaysA_inside = 8'hFF, relaysB_inside = 8'hFF;
    reg relaysEnable_inside = 0;
    reg outputEnableA_inside = 0, outputEnableB_inside = 0;
    
	//categorizing incoming data
	assign isStartCharacter = (inputData == 'h24); //$ sign

	//command ID's
	localparam CMD_VALUES_TO_FPGA = 8'h11, CMD_RELAY_BITS = 8'h12, CMD_OUTPUT_ENABLE_BITS = 8'h13, CMD_WAVEFORM_TYPE = 8'h14, CMD_RAW_VALUES = 8'h15, CMD_WAVEFORM_DATA = 8'h16, CMD_SYNC_OUT_MODE = 8'h17;

	//states named after what has already been received
	localparam IDLE = 3'd0, START = 3'd1, CMD_ID = 3'd2, LENGTH1 = 3'd3, LENGTH2 = 3'd4, PAYLOAD = 3'd5, CRC = 3'd6, CrcCheck = 3'd7;
	reg [2:0] state = IDLE, nextState = IDLE;
	
	
	//state register stepping
	always@ (posedge clk) begin
		if(reset) state <= IDLE;
        else state <= nextState;
	end
		
	assign crcCalc_next = crc32_update(crcCalc, inputData); 
	//next state logic
	always@(*)
	begin
		if(inputDataValid) 
			case(state)
				IDLE: 		if(isStartCharacter) nextState <= START;
							else nextState <= IDLE;
				START:		nextState <= CMD_ID;
				CMD_ID: 	nextState <= LENGTH1;
				LENGTH1: 	nextState <= LENGTH2;
				LENGTH2: 	nextState <= PAYLOAD;
				PAYLOAD: 	if(payloadCounter == length-1) 
								nextState <= CRC;
							else
								nextState <= state;
				CRC:		if(CrcCounter == 4-1)
								nextState <= CrcCheck;
							else
								nextState <= state;
                CrcCheck:   nextState <= IDLE;
                default:    nextState <= state;
			endcase
		else if(state == CrcCheck)
			nextState <= IDLE; //go back immediately to idle, inputDataValid will be 0.
		else
			nextState <= state; 
		
	end

 	always@ (posedge clk) begin
        if(reset) begin
			commandId <= 0;
			length <= 0;
			payloadCounter <= 0;
            CrcCounter <=0;
			crcOk <= 0;
			FTW_A <= 64'd922337203685477; //10 kHz @ 200 MHz
			FTW_B <= 64'd922337203685477; //10 kHz @ 200 MHz
			phaseWord_A <= 0;
			phaseWord_B <= 0;
            syncToggle <= 0;
			crcCalc <= 32'hFFFFFFFF;
            relaysA <= 8'hFF;
            relaysB <= 8'hFF;
            relaysEnable <= 0;
            outputEnableA <= 0;
            outputEnableB <= 0;
            waveformType_A <= 0;
            waveformType_B <= 0;
            raw_A <= 0;
            raw_B <= 0;
            syncOutChannel <= 0;
            syncOutMode <= 0;
            waveFormWriteEnableA <= 0;
            waveFormWriteEnableB <= 0;
            slew_step_posedge <= 0;
            slew_step_negedge <= 0;
		
        end else begin
            if(inputDataValid) begin
                if(state == IDLE && isStartCharacter) begin
                    startCharacter <= inputData;
                    payloadCounter <= 0; //up counting - easier to index databytes
                    CrcCounter <= 0;
                    crcOk <= 0;
                    crcCalc <= 32'hFFFFFFFF;
                end else if(state == START)
                    commandId <= inputData;
                else if(state == CMD_ID)
                    length[7:0] <= inputData;
                else if(state == LENGTH1) begin
                    length[15:8] <= inputData;
                end
                else if(state == LENGTH2) begin
                    payloadCounter <= payloadCounter + 1; //receiving the first payload byte
                    crcCalc <= crcCalc_next;
                end else if(state == PAYLOAD) begin

                    if(payloadCounter != length) begin //receiving the payload bytes
                        payloadCounter <= payloadCounter + 1;
                        crcCalc <= crcCalc_next;			
                    end else //receiving the first CRC byte
                        CrcCounter <= CrcCounter + 1; 
                        
                    //moved here to avoid multiple drivers
                    waveFormWriteEnableA <= (waveformBeingUpdatedInternal == 0);
                    waveFormWriteEnableB <= (waveformBeingUpdatedInternal == 1);
                        
                end else if(state == CRC) begin
                    if(CrcCounter != 4)
                        CrcCounter <= CrcCounter + 1; //receiving the CRC bytes
                end

            end
            
            if(state == IDLE) begin
                crcOk <= 0;
            end
            
            if(state == CrcCheck) begin
                if(crcCalc == crcRec) begin
                    crcOk <= 1;
                    if(commandId == CMD_VALUES_TO_FPGA) begin//check if CRC is okay
                        crcOk <= 1;
                        FTW_A <= FTW_A_inside;
                        FTW_B <= FTW_B_inside;
                        phaseWord_A <= phaseWord_A_inside;
                        phaseWord_B <= phaseWord_B_inside;
                        syncToggle <= syncToggle_inside ? ~syncToggle : syncToggle;
                        slew_step_posedge <= slew_step_posedge_inside;
                        slew_step_negedge <= slew_step_negedge_inside;
          
                    end else if (commandId == CMD_RELAY_BITS) begin
                        relaysA <= relaysA_inside;
                        relaysB <= relaysB_inside;
                        relaysEnable <= relaysEnable_inside;
                    end else if (commandId == CMD_OUTPUT_ENABLE_BITS) begin
                        outputEnableA <= outputEnableA_inside;
                        outputEnableB <= outputEnableB_inside;
                    end else if (commandId == CMD_WAVEFORM_TYPE) begin
                        waveformType_A <= waveformType_A_inside;
                        waveformType_B <= waveformType_B_inside;
                    end else if (commandId == CMD_RAW_VALUES) begin
                        raw_A <= raw_A_inside;
                        raw_B <= raw_B_inside;
                    end else if (commandId == CMD_WAVEFORM_DATA) begin
                        if(waveformBeingUpdatedInternal == 0)
                            waveFormWriteEnableA <= 0;
                        else if(waveformBeingUpdatedInternal == 1)
                            waveFormWriteEnableB <= 0;
                    end
                end
            end
        end

	end

	//fill data fields
	always@ (posedge clk) begin
        if(reset) begin
            waveformBeingUpdatedInternal <= 2;
		end else if(/*en && */inputDataValid) begin
            if(state == IDLE && isStartCharacter) begin
                waveformBeingUpdatedInternal <= 2;
            
            end else if(state == LENGTH2 || state == PAYLOAD) begin
                if(commandId == CMD_VALUES_TO_FPGA) begin
                    case(payloadCounter)
                        //1-8:
                        'd0: FTW_A_inside[7:0] <= inputData;
                        'd1: FTW_A_inside[15:8] <= inputData;
                        'd2: FTW_A_inside[23:16] <= inputData;
                        'd3: FTW_A_inside[31:24] <= inputData;
                        'd4: FTW_A_inside[39:32] <= inputData;
                        'd5: FTW_A_inside[47:40] <= inputData;
                        'd6: FTW_A_inside[55:48] <= inputData;
                        'd7: FTW_A_inside[63:56] <= inputData;
                        //9-16:
                        'd8:  phaseWord_A_inside[7:0] <= inputData;
                        'd9:  phaseWord_A_inside[15:8] <= inputData;
                        'd10: phaseWord_A_inside[23:16] <= inputData;
                        'd11: phaseWord_A_inside[31:24] <= inputData;
                        'd12: phaseWord_A_inside[39:32] <= inputData;
                        'd13: phaseWord_A_inside[47:40] <= inputData;
                        'd14: phaseWord_A_inside[55:48] <= inputData;
                        'd15: phaseWord_A_inside[63:56] <= inputData;
                        //17-24:
                        'd16: FTW_B_inside[7:0] <= inputData;
                        'd17: FTW_B_inside[15:8] <= inputData;
                        'd18: FTW_B_inside[23:16] <= inputData;
                        'd19: FTW_B_inside[31:24] <= inputData;
                        'd20: FTW_B_inside[39:32] <= inputData;
                        'd21: FTW_B_inside[47:40] <= inputData;
                        'd22: FTW_B_inside[55:48] <= inputData;
                        'd23: FTW_B_inside[63:56] <= inputData;
                        //25-32:
                        'd24: phaseWord_B_inside[7:0] <= inputData;
                        'd25: phaseWord_B_inside[15:8] <= inputData;
                        'd26: phaseWord_B_inside[23:16] <= inputData;
                        'd27: phaseWord_B_inside[31:24] <= inputData;
                        'd28: phaseWord_B_inside[39:32] <= inputData;
                        'd29: phaseWord_B_inside[47:40] <= inputData;
                        'd30: phaseWord_B_inside[55:48] <= inputData;
                        'd31: phaseWord_B_inside[63:56] <= inputData;
                        //
                        'd32: syncToggle_inside <= inputData;
                        'd33: slew_step_posedge_inside[7:0] <= inputData;
                        'd34: slew_step_posedge_inside[13:8] <= inputData;
                        'd35: slew_step_negedge_inside[7:0] <= inputData;
                        'd36: slew_step_negedge_inside[13:8] <= inputData;
                    endcase
                end else if(commandId == CMD_RELAY_BITS) begin
                    case(payloadCounter) //buffer driver is inverting
                        'd0: relaysA_inside <= ~{inputData[2], inputData[3], inputData[4], inputData[5], inputData[7], inputData[6], inputData[0], inputData[1]};
                        'd1: relaysB_inside <= ~{inputData[7], inputData[6], inputData[2], inputData[3], inputData[0], inputData[1], inputData[4], inputData[5]};
                        'd2: relaysEnable_inside <= inputData[0];
                    endcase
                end else if(commandId == CMD_OUTPUT_ENABLE_BITS) begin
                    case(payloadCounter)
                        'd0: outputEnableA_inside <= (inputData[0]);
                        'd1: outputEnableB_inside <= (inputData[0]);
                    endcase
                end else if(commandId == CMD_WAVEFORM_TYPE) begin
                    case(payloadCounter)
                        'd0: waveformType_A_inside <= inputData;
                        'd1: waveformType_B_inside <= inputData;
                    endcase
                end else if (commandId == CMD_RAW_VALUES) begin
                    case(payloadCounter)
                        'd0: raw_A_inside[7:0] <=inputData;
                        'd1: raw_A_inside[13:8] <= inputData & 8'h3F;
                        'd2: raw_B_inside[7:0] <=inputData;
                        'd3: raw_B_inside[13:8] <= inputData & 8'h3F;
                    endcase
                end else if(commandId == CMD_SYNC_OUT_MODE) begin
                    case(payloadCounter)
                        'd0: syncOutChannel_inside <= inputData[1:0];
                        'd1: syncOutMode_inside[7:0] <= inputData;
                        'd2: syncOutMode_inside[15:8] <= inputData;
                    endcase
                end else if(commandId == CMD_WAVEFORM_DATA) begin
                    if(payloadCounter == 1) begin //starts from 1 because 0 is unreliable, not stable inside
                        waveFormDataCounter <= 0;
                        waveformBeingUpdatedInternal <= inputData[1:0];
                    end else if (payloadCounter >= 2 && payloadCounter < length) begin //2nd databyte is the first valid dataPoint, when payloadCounter == length, that is already the first crc receive byte
                        if(payloadCounter[0] == 0) begin
                            waveFormData[7:0] <= inputData;
                        end else begin
                            waveFormData[13:8] <=  inputData & 8'h3F;
                            waveFormDataCounter <= waveFormDataCounter + 1;
                            waveFormWriteToggle <= ~waveFormWriteToggle;
                        end
                        //wf receive example:
                        //length = 6 -> 4 databytes -> 2 dataPoints
                        //payloadCounter 0 nothing
                        //payloadCounter 1 waveformBeingUpdatedInternal
                        //payloadCounter 2 data0 lsb -> payloadCounter[0] = 0
                        //payloadCounter 3 data0 msb -> payloadCounter[0] = 1
                        //payloadCounter 4 data 1 lsb -> payloadCounter[0] = 0
                        //payloadCounter 5 data 1 msb -> payloadCounter[0] = 1
                        //payloadCounter 6 nothing, CRC received's first byte
                    end
                end
            end
            if(state == PAYLOAD || state == CRC) begin
                case(CrcCounter)
                    'd0: crcRec[7:0] <= inputData;
                    'd1: crcRec[15:8] <= inputData;
                    'd2: crcRec[23:16] <= inputData;
                    'd3: crcRec[31:24] <= inputData;
                endcase
            end
		end
	end


	//debug
	assign debug = state;
    
    function [31:0] crc32_update;
        input [31:0] crc_in;
        input [7:0] data;
        reg [31:0] crc;
        integer i;
    begin
        crc = crc_in ^ data;

        for (i = 0; i < 8; i = i + 1) begin
            if (crc[0])
                crc = (crc >> 1) ^ 32'hEDB88320;
            else
                crc = (crc >> 1);
        end

        crc32_update = crc;
    end
    endfunction

endmodule




