/*
 * Top Module - PicoRV32 SoC
 * Tang Nano 9K (GW1NR-LV9QN88PC6/I5)
 *
 * Bellek Haritasi:
 *   0x00000000 - 0x00001FFF : BRAM (8KB)
 *   0x02000000              : GPIO (LED cikisi)
 */

module top (
    input  wire       clk,       // 27MHz kristal osilatoru
    output wire [5:0] led        // 6 adet onboard LED
);

    // Dahili Power-On Reset (Fiziksel butona olan bagimliligi ve pin cakismalarini kaldirir)
    // BRAM'in tam olarak baslamasi icin 65535 dongu bekliyoruz (~2.5 milisaniye)
    reg [15:0] reset_cnt = 0;
    wire internal_resetn = &reset_cnt;
    always @(posedge clk) begin
        if (!internal_resetn) reset_cnt <= reset_cnt + 1;
    end

    // PicoRV32 bellek arayuzu sinyalleri
    wire        mem_valid;
    wire        mem_ready;
    wire [31:0] mem_addr;
    wire [31:0] mem_wdata;
    wire [ 3:0] mem_wstrb;
    wire [31:0] mem_rdata;
    wire        mem_instr;

    // Adres dekodlama
    wire bram_sel = (mem_addr[31:24] == 8'h00);  // 0x00xxxxxx -> BRAM
    wire gpio_sel = (mem_addr[31:24] == 8'h02);  // 0x02xxxxxx -> GPIO

    // Alt modul sinyalleri
    wire [31:0] bram_rdata;
    wire [31:0] gpio_rdata;
    wire        bram_ready;
    wire        gpio_ready;

    // Okuma verisi multiplexer
    assign mem_rdata = gpio_sel ? gpio_rdata : bram_rdata;
    assign mem_ready = gpio_sel ? gpio_ready : bram_ready;

    // ===== PicoRV32 Islemci =====
    picorv32 #(
        .ENABLE_COUNTERS     (0),
        .ENABLE_COUNTERS64   (0),
        .ENABLE_REGS_16_31   (1),
        .ENABLE_REGS_DUALPORT(1),
        .BARREL_SHIFTER      (0),
        .TWO_CYCLE_COMPARE   (0),
        .TWO_CYCLE_ALU       (0),
        .COMPRESSED_ISA      (0),
        .CATCH_MISALIGN      (0),
        .CATCH_ILLINSN       (0),
        .ENABLE_MUL          (0),
        .ENABLE_DIV          (0),
        .ENABLE_IRQ          (0),
        .STACKADDR           (32'h 0000_1FFC)
    ) cpu (
        .clk        (clk             ),
        .resetn     (internal_resetn ),
        .mem_valid  (mem_valid ),
        .mem_ready  (mem_ready ),
        .mem_addr   (mem_addr  ),
        .mem_wdata  (mem_wdata ),
        .mem_wstrb  (mem_wstrb ),
        .mem_rdata  (mem_rdata ),
        .mem_instr  (mem_instr ),

        // Kullanilmayan portlar
        .mem_la_read  (),
        .mem_la_write (),
        .mem_la_addr  (),
        .mem_la_wdata (),
        .mem_la_wstrb (),

        .pcpi_valid (),
        .pcpi_insn  (),
        .pcpi_rs1   (),
        .pcpi_rs2   (),
        .pcpi_wr    (1'b0 ),
        .pcpi_rd    (32'b0),
        .pcpi_wait  (1'b0 ),
        .pcpi_ready (1'b0 ),

        .irq (32'b0),
        .eoi (),

        .trap  (),
        .trace_valid (),
        .trace_data  ()
    );

    // ===== BRAM Bellek =====
    memory bram (
        .clk   (clk                      ),
        .valid (mem_valid & bram_sel      ),
        .ready (bram_ready               ),
        .addr  (mem_addr                 ),
        .wdata (mem_wdata                ),
        .wstrb (mem_wstrb                ),
        .rdata (bram_rdata               )
    );

    // ===== GPIO (LED Kontrolu) =====
    gpio gpio_inst (
        .clk    (clk                     ),
        .resetn (internal_resetn         ),
        .valid  (mem_valid & gpio_sel    ),
        .ready  (gpio_ready             ),
        .wdata  (mem_wdata              ),
        .wstrb  (mem_wstrb              ),
        .rdata  (gpio_rdata             ),
        .led    (led                    )
    );

endmodule
