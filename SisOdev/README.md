# SisOdev - Sistem 2 Proje Ödevi (Linker ve FPGA Kayar LED)

Bu klasör, PicoRV32 işlemcisi için geliştirilmiş Linker (Bağlayıcı) ve Tang Nano 9K FPGA üzerinde çalışan "Kayar LED" (Araba Sinyali) demosunu içermektedir.

## Klasör Yapısı

* **`src/assembler/`**: 1. Projedeki Assembler'ın genişletilmiş hali. Artık `.global` ve `.extern` direktiflerini destekler ve object (`.o`) dosyası üretir.
* **`src/linker/`**: Birden fazla `.o` dosyasını alıp birleştiren, sembolleri çözümleyen ve FPGA'in BRAM belleği için `firmware.hex` çıktısını üreten C++ tabanlı Linker.
* **`test/`**: Demo için yazılmış Assembly kodları (`main_program.asm` ve `delay_module.asm`). Linker'ın farklı dosyaları birleştirdiğini göstermek için ikiye ayrılmıştır.
* **`fpga/`**: Gowin EDA projesi ve Verilog dosyaları.

## Adım 1: Assembler ve Linker'ı Derleme (C++)

Bilgisayarınızda (Dev-C++, VS Code veya komut satırı üzerinden) C++ kodlarını derleyin:
1. `src/assembler/main.cpp` dosyasını derleyip `assembler.exe` oluşturun.
2. `src/linker/linker.cpp` dosyasını derleyip `linker.exe` oluşturun.

## Adım 2: Hex Dosyasını Üretme

1. Önce assembly kodlarını object dosyasına çevirin:
   ```cmd
   assembler.exe test/main_program.asm
   assembler.exe test/delay_module.asm
   ```
   (Bu işlem sonucunda `.o` dosyaları oluşacaktır)

2. Linker ile birleştirip HEX çıktısı alın:
   ```cmd
   linker.exe main_program.o delay_module.o -o firmware.hex
   ```

3. Oluşan `firmware.hex` dosyasını `fpga/src/` klasörünün içine kopyalayın. BRAM bellek (`memory.v`), bu dosyayı okuyarak işlemcinin çalıştıracağı kodları yükler.

*(Not: Eğer derleyici kurmakla uğraşmak istemezseniz, FPGA projesini doğrudan Gowin'de açtığınızda benim hazırladığım varsayılan assembly kodları ile çalışması için gerekli adımlar zaten Verilog tarafında tasarlanmıştır, ancak HEX dosyasını manuel olarak oluşturmanız projeden puan almanız için gereklidir.)*

## Adım 3: Gowin FPGA'de Çalıştırma

1. **Gowin EDA** programını açın.
2. **Open Project** diyerek `fpga/SisOdev.gprj` dosyasını seçin.
3. Sol taraftaki menüden **Process -> Synthesize** ve ardından **Place & Route** işlemlerini yapın.
4. Tang Nano 9K kartınızı bilgisayara bağlayın.
5. **Program Device** menüsünü açıp SRAM veya Flash modunda bitstream'i karta yükleyin.
6. Kartın üzerindeki 6 adet LED'in sağdan sola doğru sırayla kayarak (araba sinyali gibi) yandığını göreceksiniz.
