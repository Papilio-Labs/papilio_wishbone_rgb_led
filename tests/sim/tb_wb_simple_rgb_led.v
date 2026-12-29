`timescale 1ns/1ps
// Self-checking testbench for wb_simple_rgb_led (+ ws2812b_controller).
// Checks register read/write, the busy flag and the WS2812B bit stream (24 bits, GRB order).
module tb_wb_simple_rgb_led;
    reg clk = 0, rst = 1;
    reg  [15:0] wb_adr_i = 0;
    reg  [31:0] wb_dat_i = 0;
    wire [31:0] wb_dat_o;
    reg  [3:0]  wb_sel_i = 4'h1;
    reg         wb_we_i = 0, wb_cyc_i = 0, wb_stb_i = 0;
    wire        wb_ack_o;
    wire        led_out;
    integer errors = 0;
    reg [31:0] rd;
    reg [23:0] frame;

    wb_simple_rgb_led dut (
        .clk(clk), .rst(rst),
        .wb_adr_i(wb_adr_i), .wb_dat_i(wb_dat_i), .wb_dat_o(wb_dat_o), .wb_sel_i(wb_sel_i),
        .wb_we_i(wb_we_i), .wb_cyc_i(wb_cyc_i), .wb_stb_i(wb_stb_i), .wb_ack_o(wb_ack_o),
        .led_out(led_out));

    always #18.5 clk = ~clk;   // 27 MHz

    task wb_write(input [15:0] a, input [7:0] d);
        begin
            @(negedge clk);
            wb_adr_i = a; wb_dat_i = {24'h0, d}; wb_we_i = 1; wb_cyc_i = 1; wb_stb_i = 1;
            @(posedge clk); while (!wb_ack_o) @(posedge clk);
            @(negedge clk); wb_cyc_i = 0; wb_stb_i = 0; wb_we_i = 0;
            @(negedge clk);
        end
    endtask

    task wb_read(input [15:0] a, output [31:0] d);
        begin
            @(negedge clk);
            wb_adr_i = a; wb_we_i = 0; wb_cyc_i = 1; wb_stb_i = 1;
            @(posedge clk); while (!wb_ack_o) @(posedge clk);
            #1 d = wb_dat_o;
            @(negedge clk); wb_cyc_i = 0; wb_stb_i = 0;
            @(negedge clk);
        end
    endtask

    // Background decoder: every frame on led_out is decoded into last_frame (GRB). Sample 15 clocks into each
    // 33-clock bit cell: a 0 bit is high for 10 clocks, a 1 bit for 21.
    reg [23:0] last_frame = 24'hxxxxxx;
    integer frames = 0;
    initial begin : decoder
        integer b;
        forever begin
            @(posedge led_out);
            for (b = 23; b >= 0; b = b - 1) begin
                repeat (15) @(posedge clk);
                frame[b] = led_out;
                repeat (18) @(posedge clk);
                if (b != 0) while (!led_out) @(posedge clk);
            end
            last_frame = frame;
            frames = frames + 1;
        end
    end

    // Wait up to 'cycles' clocks for the frame count to pass 'n', then compare the last frame
    task expect_frame(input integer n, input [7:0] g, input [7:0] r, input [7:0] bl, input integer cycles);
        integer t;
        begin
            t = 0;
            while (frames <= n && t < cycles) begin @(posedge clk); t = t + 1; end
            if (frames <= n) begin
                $display("ERROR: no frame sent (expected 0x%06X)", {g, r, bl}); errors = errors + 1;
            end else if (last_frame !== {g, r, bl}) begin
                $display("ERROR: frame 0x%06X, expected 0x%06X", last_frame, {g, r, bl}); errors = errors + 1;
            end
        end
    endtask

    initial begin
        $display("Starting tb_wb_simple_rgb_led");
        repeat (5) @(posedge clk); rst = 0; repeat (5) @(posedge clk);

        // Reset values and busy
        wb_read(16'h0, rd); if (rd !== 0) begin $display("ERROR: green reset 0x%08X", rd); errors = errors + 1; end
        wb_read(16'h3, rd); if (rd !== 0) begin $display("ERROR: busy at idle 0x%08X", rd); errors = errors + 1; end

        // Register readback
        wb_write(16'h0, 8'h11); wb_write(16'h1, 8'h22); wb_write(16'h2, 8'h33);
        wb_read(16'h0, rd); if (rd !== 32'h11) begin $display("ERROR: green 0x%08X", rd); errors = errors + 1; end
        wb_read(16'h1, rd); if (rd !== 32'h22) begin $display("ERROR: red 0x%08X", rd); errors = errors + 1; end
        wb_read(16'h2, rd); if (rd !== 32'h33) begin $display("ERROR: blue 0x%08X", rd); errors = errors + 1; end

        // The last write schedules one update; wait for it and decode the frame
        expect_frame(0, 8'h11, 8'h22, 8'h33, 3000);
        wb_read(16'h3, rd); if (rd[0] !== 1'b1) begin $display("ERROR: busy not set during frame (0x%08X)", rd); errors = errors + 1; end
        repeat (4000) @(posedge clk);
        wb_read(16'h3, rd); if (rd[0] !== 1'b0) begin $display("ERROR: busy still set after reset gap (0x%08X)", rd); errors = errors + 1; end

        // Writes spaced like slow SPI transfers (more than the 1000-clock update delay apart).
        // Whatever frames are sent, the final one must show all three new values.
        wb_write(16'h0, 8'hA5);
        repeat (1500) @(posedge clk);
        wb_write(16'h1, 8'h5A);
        repeat (1500) @(posedge clk);
        wb_write(16'h2, 8'hC3);
        repeat (12000) @(posedge clk);
        if (last_frame !== {8'hA5, 8'h5A, 8'hC3}) begin
            $display("ERROR: after spaced writes the LED shows 0x%06X, expected 0x%06X", last_frame, {8'hA5, 8'h5A, 8'hC3});
            errors = errors + 1;
        end

        if (errors == 0) $display("tb_wb_simple_rgb_led: ALL TESTS PASSED");
        else             $display("tb_wb_simple_rgb_led: %0d ERRORS", errors);
        $finish;
    end

    initial begin #20000000; $display("tb_wb_simple_rgb_led: TIMEOUT"); $finish; end
endmodule
