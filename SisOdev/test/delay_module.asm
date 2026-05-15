# Gecikme modulu
# delay fonksiyonu yaklasik 0.5 saniye bekler (27MHz saat ile)
# Bu modul main_program tarafindan cagirilir

.global delay

.text

delay:
    lui   t2, 0x0018C000     # t2 = ~1.6 milyon dongu (~0.5 saniye)
    addi  t2, t2, 0          # (deger ayarlamasi)

delay_loop:
    addi  t2, t2, -1          # t2 = t2 - 1
    bne   t2, zero, delay_loop # t2 != 0 ise tekrar don
    jalr  zero, ra, 0         # Return (ra adresine don)

.end
