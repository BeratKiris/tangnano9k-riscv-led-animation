/*
 * GPIO Modulu
 * Memory-mapped I/O - LED cikislari
 * Adres: 0x02000000
 *
 * Tang Nano 9K LED'leri aktif-dusuk (active-low)
 * GPIO register'a 1 yazildiginda LED yanar
 */

module gpio (
    input  wire        clk,
    input  wire        resetn,
    input  wire        valid,
    output reg         ready,
    input  wire [31:0] wdata,
    input  wire [ 3:0] wstrb,
    output reg  [31:0] rdata,
    output wire [5:0]  led
);

    // GPIO cikis register'i
    reg [31:0] gpio_out;

    // Tang Nano 9K LED'leri aktif-dusuk, bu yuzden ters ceviriyoruz
    assign led = ~gpio_out[5:0];

    always @(posedge clk) begin
        ready <= 0;

        if (!resetn) begin
            gpio_out <= 32'h0;
        end else if (valid && !ready) begin
            ready <= 1;
            rdata <= gpio_out;

            // Byte-enable yazma
            if (wstrb[0]) gpio_out[ 7: 0] <= wdata[ 7: 0];
            if (wstrb[1]) gpio_out[15: 8] <= wdata[15: 8];
            if (wstrb[2]) gpio_out[23:16] <= wdata[23:16];
            if (wstrb[3]) gpio_out[31:24] <= wdata[31:24];
        end
    end

endmodule
