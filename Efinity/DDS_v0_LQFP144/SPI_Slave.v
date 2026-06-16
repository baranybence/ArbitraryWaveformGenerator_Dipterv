module SPI_Slave(
    input sclk,
    input MOSI,
    output MISO,
    input SS_N,
    input reset,
    output reg [7:0] dataReceived,
    input [7:0] dataToBeSent,
    output reg receiveReady,
    input fifo_full,
    input fifoResetDone,
    output byte_toggle
    );

    reg byte_toggle_reg = 0;
    assign byte_toggle = byte_toggle_reg;
    

    reg [7:0] receiveShfiftReg = 0;
    reg [2:0] receiveBitCounter   = 0;
    
    reg first_edge = 0;
    
    always @(posedge sclk or posedge SS_N or posedge reset) begin
        if (SS_N | reset) begin
            receiveBitCounter    <= 0;
            receiveReady <= 0;
            receiveShfiftReg <= 0;
            first_edge <= 0;
            //byte_toggle_reg <= 0;
        end else begin
            receiveReady <= 0; // default
            
            if(first_edge) begin
                first_edge <= 0;
            end else begin
                // Mode 3: sample on rising edge
                receiveShfiftReg <= {receiveShfiftReg[6:0], MOSI};
                receiveBitCounter   <= receiveBitCounter + 1;

                if (receiveBitCounter == 3'd7) begin
                    dataReceived <= {receiveShfiftReg[6:0], MOSI};
                    byte_toggle_reg <= ~byte_toggle_reg; // EVENT ONLY
                    receiveReady <= 1;
                    receiveBitCounter <= 0;
                end
            end
        end
    end

endmodule