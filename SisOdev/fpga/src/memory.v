/*
 * BRAM Bellek Modulu
 * 8KB (2048 x 32-bit) Block RAM
 * firmware.hex dosyasindan baslangiç degerleri yuklenir
 */

module memory (
    input  wire        clk,
    input  wire        valid,
    output reg         ready,
    input  wire [31:0] addr,
    input  wire [31:0] wdata,
    input  wire [ 3:0] wstrb,
    output reg  [31:0] rdata
);

    // 2048 x 32-bit = 8KB BRAM
    reg [31:0] mem [0:2047];

    // Firmware'i BRAM'e dogrudan Verilog icinde yukle (Gowin HEX dosyasi okuma sorununu asmak icin)
    initial begin
        mem[0]  = 32'h02000537; // LUI a0, 0x02000000
        mem[1]  = 32'h00100293; // ADDI t0, zero, 1
        mem[2]  = 32'h00552023; // SW t0, 0(a0)
        mem[3]  = 32'h018000ef; // JAL ra, delay
        mem[4]  = 32'h00129293; // SLLI t0, t0, 1
        mem[5]  = 32'h03f2f313; // ANDI t1, t0, 0x3F
        mem[6]  = 32'hfe0318e3; // BNE t1, zero, slide_loop
        mem[7]  = 32'h00100293; // ADDI t0, zero, 1
        mem[8]  = 32'hfe9ff06f; // JAL zero, slide_loop
        
        mem[9]  = 32'h0018c3b7; // LUI t2, 0x0018C000
        mem[10] = 32'h00038393; // ADDI t2, t2, 0
        mem[11] = 32'hfff38393; // ADDI t2, t2, -1
        mem[12] = 32'hfe039ee3; // BNE t2, zero, delay_loop
        mem[13] = 32'h00008067; // JALR zero, ra, 0
    end

    always @(posedge clk) begin
        ready <= 0;
        if (valid && !ready) begin
            ready <= 1;
            rdata <= mem[addr[12:2]]; // Word-aligned adres (bit[1:0] atilir)

            // Byte-enable yazma
            if (wstrb[0]) mem[addr[12:2]][ 7: 0] <= wdata[ 7: 0];
            if (wstrb[1]) mem[addr[12:2]][15: 8] <= wdata[15: 8];
            if (wstrb[2]) mem[addr[12:2]][23:16] <= wdata[23:16];
            if (wstrb[3]) mem[addr[12:2]][31:24] <= wdata[31:24];
        end
    end

endmodule
