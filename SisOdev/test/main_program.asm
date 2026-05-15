# Ana LED kontrol programi - Kayar LED (Araba Sinyali)
# Bu modul GPIO adresine LED deseni yazar
# Extern: delay fonksiyonu delay_module.asm dosyasindan gelir

.global _start
.extern delay

.text

_start:
    # GPIO base address = 0x02000000
    lui   a0, 0x02000000    # a0 = GPIO base adresi (0x02000000)
    addi  t0, zero, 1       # t0 = LED deseni (ilk LED yak)

slide_loop:
    sw    t0, 0(a0)          # LED desenini GPIO'ya yaz
    jal   ra, delay          # Gecikme fonksiyonunu cagir
    slli  t0, t0, 1          # Deseni bir bit sola kaydir
    andi  t1, t0, 0x3F       # 6 LED maski (Tang Nano 9K'da 6 LED)
    bne   t1, zero, slide_loop  # Henuz tasmadiysa devam et
    addi  t0, zero, 1        # Basa don (ilk LED)
    jal   zero, slide_loop   # Donguye gir

.end
