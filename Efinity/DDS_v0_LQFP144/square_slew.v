module slew_rate_square_gen #(
    parameter PHASE_WIDTH = 64,
    parameter OUTPUT_WIDTH = 14
)(
    input  wire                    clk,
    input  wire                    rst,           
    input  wire [PHASE_WIDTH-1:0]  phase,
    input  wire [OUTPUT_WIDTH-1:0] slew_rate_pos, 
    input  wire [OUTPUT_WIDTH-1:0] slew_rate_neg, 
    output reg  [OUTPUT_WIDTH-1:0] current_out
);

    // STAGE 1 REG
    reg [OUTPUT_WIDTH-1:0] target_r;
    reg [OUTPUT_WIDTH-1:0] active_slew_r;

    // STAGE 2 REG
    reg [OUTPUT_WIDTH-1:0] target_r2;
    reg [OUTPUT_WIDTH-1:0] active_slew_r2;
    reg                    step_up;
    reg                    step_down;

    // STAGE 3 REG
    reg [OUTPUT_WIDTH:0]   next_val_ext; 
    wire [OUTPUT_WIDTH-1:0] next_val_sat;

    // STAGE 1
    always @(posedge clk) begin
        if (rst) begin
            target_r      <= {OUTPUT_WIDTH{1'b0}};
            active_slew_r <= {OUTPUT_WIDTH{1'b0}};
        end else begin
            // Generate raw square wave target
            target_r      <= phase[PHASE_WIDTH-1] ? {OUTPUT_WIDTH{1'b1}} : {OUTPUT_WIDTH{1'b0}};
            
            // select slew rate based on target direction
            active_slew_r <= phase[PHASE_WIDTH-1] ? slew_rate_pos : slew_rate_neg;
        end
    end

    // STAGE 2
    always @(posedge clk) begin
        if (rst) begin
            target_r2      <= {OUTPUT_WIDTH{1'b0}};
            active_slew_r2 <= {OUTPUT_WIDTH{1'b0}};
            step_up        <= 1'b0;
            step_down      <= 1'b0;
        end else begin
            target_r2      <= target_r;
            active_slew_r2 <= active_slew_r;
            
            // Compare current output to our pipelined target
            step_up        <= (current_out < target_r);
            step_down      <= (current_out > target_r);
        end
    end

  // STAGE 3
    always @(*) begin
        if (step_up) begin
            next_val_ext = {1'b0, current_out} + {1'b0, active_slew_r2};
        end else if (step_down) begin
            next_val_ext = {1'b0, current_out} - {1'b0, active_slew_r2};
        end else begin
            next_val_ext = {1'b0, current_out};
        end
    end

    // clamp
    assign next_val_sat = (step_up   && (next_val_ext[OUTPUT_WIDTH] || next_val_ext[OUTPUT_WIDTH-1:0] > target_r2)) ? target_r2 :
                          (step_down && (next_val_ext[OUTPUT_WIDTH] || next_val_ext[OUTPUT_WIDTH-1:0] < target_r2)) ? target_r2 : 
                          next_val_ext[OUTPUT_WIDTH-1:0];

    // Output Register
    always @(posedge clk) begin
        if (rst) begin
            current_out <= {OUTPUT_WIDTH{1'b0}};
        end else begin
            current_out <= next_val_sat;
        end
    end

endmodule