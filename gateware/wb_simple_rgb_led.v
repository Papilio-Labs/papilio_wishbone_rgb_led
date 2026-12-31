// SPDX-License-Identifier: MIT
// Wishbone RGB LED Controller using simple_spi_led core
// (Copied from project gateware)
//
// Register map (byte-addressed, 8-bit values):
//   0x00: led_green  (write/read)
//   0x01: led_red    (write/read)
//   0x02: led_blue   (write/read)
//   0x03: ctrl       (read: bit0 = busy)
//
// 32-bit Wishbone bus: writes use wb_dat_i[7:0], reads zero-extend to 32 bits.
// Address bits [1:0] select the register; upper bits are ignored.

module wb_simple_rgb_led (
    input wire clk,
    input wire rst,

    // 32-bit Wishbone Slave Interface
    input wire [15:0] wb_adr_i,
    input wire [31:0] wb_dat_i,
    output reg [31:0] wb_dat_o,
    input wire [3:0]  wb_sel_i,
    input wire wb_we_i,
    input wire wb_cyc_i,
    input wire wb_stb_i,
    output reg wb_ack_o,

    // WS2812B LED output
    output wire led_out
);

    // Controller busy flag (declared before use in the register read mux)
    wire busy;

    // Color registers
    reg [7:0] led_green;
    reg [7:0] led_red;
    reg [7:0] led_blue;
    reg update_trigger;
    
    // Wishbone interface
    always @(posedge clk or posedge rst) begin
        if (rst) begin
            led_green <= 8'h00;
            led_red <= 8'h00;
            led_blue <= 8'h00;
            update_trigger <= 0;
            wb_ack_o <= 0;
            wb_dat_o <= 32'h00000000;
        end else begin
            wb_ack_o <= 0;
            update_trigger <= 0;
            
            if (wb_cyc_i && wb_stb_i && !wb_ack_o) begin
                wb_ack_o <= 1;
                
                if (wb_we_i) begin
                    case (wb_adr_i[1:0])
                        2'h0: begin
                            led_green <= wb_dat_i[7:0];
                            update_trigger <= 1;  // Auto-update on any color write
                        end
                        2'h1: begin
                            led_red <= wb_dat_i[7:0];
                            update_trigger <= 1;
                        end
                        2'h2: begin
                            led_blue <= wb_dat_i[7:0];
                            update_trigger <= 1;
                        end
                    endcase
                end else begin
                    // Read
                    case (wb_adr_i[1:0])
                        2'h0: wb_dat_o <= {24'h0, led_green};
                        2'h1: wb_dat_o <= {24'h0, led_red};
                        2'h2: wb_dat_o <= {24'h0, led_blue};
                        2'h3: wb_dat_o <= {31'b0, busy};
                    endcase
                end
            end
        end
    end
    
    // Trigger LED update after write
    reg start;
    reg [15:0] start_delay;
    always @(posedge clk or posedge rst) begin
        if (rst) begin
            start <= 0;
            start_delay <= 0;
        end else begin
            start <= 0;
            if (update_trigger) begin
                start_delay <= 1000;  // ~37us delay
            end else if (start_delay > 1) begin
                start_delay <= start_delay - 1;
            end else if (start_delay == 1 && !busy) begin
                // Delay elapsed and the controller is idle: send the frame.
                // If a frame is still being sent, hold here so the latest colour is not lost.
                start <= 1;
                start_delay <= 0;
            end
        end
    end
    
    // WS2812B controller
    ws2812b_controller #(
        .CLOCK_FREQ(27000000)
    ) ws2812b_inst (
        .clk(clk),
        .rst(rst),
        .start(start),
        .busy(busy),
        .led_data({led_green, led_red, led_blue}),
        .led_out(led_out)
    );

endmodule
