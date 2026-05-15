/*
 * RV32I Linker (Baglayici)
 * Birden fazla object (.o) dosyasini birlestirerek
 * tek bir yurutulebilir dosya veya HEX ciktisi olusturur.
 *
 * Kullanim: linker <dosya1.o> <dosya2.o> ... [-o cikti.hex]
 *
 * Islemler:
 * 1. Object dosyalari oku
 * 2. Text section'lari birlestir
 * 3. Sembol cozumle (Global/Extern eslestirme)
 * 4. Relocation uygula (adres baglama)
 * 5. HEX ciktisi olustur
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <string>
#include <iomanip>
#include <cstring>
#include <cstdint>
#include <algorithm>

#define MAX_MEMORY 65536

// ========== Veri Yapilari ==========

enum SymbolBinding { SYM_LOCAL, SYM_GLOBAL, SYM_EXTERN };
enum SymbolSection { SEC_TEXT, SEC_DATA, SEC_UNDEF };

enum RelocType {
    R_RISCV_JAL = 1,
    R_RISCV_BRANCH = 2,
    R_RISCV_HI20 = 3,
    R_RISCV_LO12_I = 4,
    R_RISCV_LO12_S = 5
};

struct Symbol {
    std::string name;
    int address;
    SymbolBinding binding;
    SymbolSection section;
    int fileIndex;      // Hangi object dosyasina ait
};

struct Relocation {
    int offset;
    RelocType type;
    std::string symbol;
    int fileIndex;
};

struct ObjectFile {
    std::string filename;
    int textSize;
    int dataSize;
    std::vector<uint32_t> textWords;
    std::vector<uint32_t> dataWords;
    std::vector<Symbol> symbols;
    std::vector<Relocation> relocations;
    int textBaseAddr;   // Linklemeden sonra atanan baz adres
    int dataBaseAddr;
};

// ========== Yardimci Fonksiyonlar ==========

std::string trimStr(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, last - first + 1);
}

RelocType parseRelocType(const std::string& s) {
    if (s == "R_RISCV_JAL")    return R_RISCV_JAL;
    if (s == "R_RISCV_BRANCH") return R_RISCV_BRANCH;
    if (s == "R_RISCV_HI20")   return R_RISCV_HI20;
    if (s == "R_RISCV_LO12_I") return R_RISCV_LO12_I;
    if (s == "R_RISCV_LO12_S") return R_RISCV_LO12_S;
    return R_RISCV_JAL;
}

SymbolBinding parseBinding(const std::string& s) {
    if (s == "GLOBAL") return SYM_GLOBAL;
    if (s == "EXTERN") return SYM_EXTERN;
    return SYM_LOCAL;
}

SymbolSection parseSection(const std::string& s) {
    if (s == "DATA") return SEC_DATA;
    if (s == "UNDEF") return SEC_UNDEF;
    return SEC_TEXT;
}

// ========== Object Dosya Okuma ==========

bool readObjectFile(const std::string& filename, ObjectFile& obj) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "HATA: Object dosya acilamadi: " << filename << std::endl;
        return false;
    }

    obj.filename = filename;
    obj.textSize = 0;
    obj.dataSize = 0;
    obj.textBaseAddr = 0;
    obj.dataBaseAddr = 0;

    std::string line;
    std::string currentSection = "";

    while (std::getline(file, line)) {
        line = trimStr(line);
        if (line.empty() || line[0] == '#') continue;

        // Section basliklari
        if (line == ".symbols") { currentSection = "symbols"; continue; }
        if (line == ".end_symbols") { currentSection = ""; continue; }
        if (line == ".relocations") { currentSection = "relocations"; continue; }
        if (line == ".end_relocations") { currentSection = ""; continue; }
        if (line == ".text") { currentSection = "text"; continue; }
        if (line == ".end_text") { currentSection = ""; continue; }
        if (line == ".data") { currentSection = "data"; continue; }
        if (line == ".end_data") { currentSection = ""; continue; }

        // Header bilgileri
        if (line.substr(0, 11) == ".text_size ") {
            obj.textSize = stoi(line.substr(11));
            continue;
        }
        if (line.substr(0, 11) == ".data_size ") {
            obj.dataSize = stoi(line.substr(11));
            continue;
        }
        if (line == ".objfile") continue;

        // Symbols
        if (currentSection == "symbols") {
            std::istringstream ss(line);
            Symbol sym;
            std::string bindStr, secStr, addrStr;
            ss >> sym.name >> bindStr >> secStr >> addrStr;
            sym.binding = parseBinding(bindStr);
            sym.section = parseSection(secStr);
            sym.address = stoi(addrStr, nullptr, 16);
            sym.fileIndex = 0;
            obj.symbols.push_back(sym);
        }

        // Relocations
        if (currentSection == "relocations") {
            std::istringstream ss(line);
            Relocation rel;
            std::string offsetStr, typeStr;
            ss >> offsetStr >> typeStr >> rel.symbol;
            rel.offset = stoi(offsetStr, nullptr, 16);
            rel.type = parseRelocType(typeStr);
            rel.fileIndex = 0;
            obj.relocations.push_back(rel);
        }

        // Text section
        if (currentSection == "text") {
            uint32_t word = stoul(line, nullptr, 16);
            obj.textWords.push_back(word);
        }

        // Data section
        if (currentSection == "data") {
            uint32_t word = stoul(line, nullptr, 16);
            obj.dataWords.push_back(word);
        }
    }

    file.close();
    return true;
}

// ========== JAL Encoding ==========

uint32_t encodeJImm(int imm) {
    uint32_t encoded = 0;
    encoded |= ((imm & 0x100000) << 11); // imm[20] -> bit 31
    encoded |= ((imm & 0x7FE) << 20);    // imm[10:1] -> bits 30:21
    encoded |= ((imm & 0x800) << 9);     // imm[11] -> bit 20
    encoded |= (imm & 0xFF000);          // imm[19:12] -> bits 19:12
    return encoded;
}

// ========== Branch Encoding ==========

uint32_t encodeBImm(int imm) {
    uint32_t encoded = 0;
    encoded |= ((imm & 0x1000) << 19); // imm[12] -> bit 31
    encoded |= ((imm & 0x7E0) << 20);  // imm[10:5] -> bits 30:25
    encoded |= ((imm & 0x1E) << 7);    // imm[4:1] -> bits 11:8
    encoded |= ((imm & 0x800) >> 4);   // imm[11] -> bit 7
    return encoded;
}

// ========== Ana Linker ==========

int main(int argc, char* argv[]) {

    std::cout << "========================================" << std::endl;
    std::cout << "  RV32I Linker v1.0" << std::endl;
    std::cout << "========================================" << std::endl << std::endl;

    if (argc < 2) {
        std::cerr << "Kullanim: linker <dosya1.o> <dosya2.o> ... [-o cikti.hex]" << std::endl;
        return 1;
    }

    // Argumanlari parse et
    std::vector<std::string> inputFiles;
    std::string outputFile = "output.hex";

    for (int i = 1; i < argc; i++) {
        if (std::string(argv[i]) == "-o" && i + 1 < argc) {
            outputFile = argv[++i];
        } else {
            inputFiles.push_back(argv[i]);
        }
    }

    // ===== ADIM 1: Object dosyalari oku =====
    std::cout << "[1/5] Object dosyalar okunuyor..." << std::endl;
    std::vector<ObjectFile> objects;
    for (size_t i = 0; i < inputFiles.size(); i++) {
        ObjectFile obj;
        if (!readObjectFile(inputFiles[i], obj)) {
            return 1;
        }
        // fileIndex guncelle
        for (auto& sym : obj.symbols) sym.fileIndex = i;
        for (auto& rel : obj.relocations) rel.fileIndex = i;
        objects.push_back(obj);
        std::cout << "  + " << inputFiles[i]
                  << " (text: " << obj.textSize << " byte, "
                  << "symbols: " << obj.symbols.size() << ", "
                  << "relocations: " << obj.relocations.size() << ")" << std::endl;
    }

    // ===== ADIM 2: Section birlestirme ve adres atama =====
    std::cout << std::endl << "[2/5] Section'lar birlestiriliyor..." << std::endl;
    int currentTextAddr = 0;
    int currentDataAddr = 0;

    // Once toplam text boyutunu hesapla, data ondan sonra gelecek
    for (auto& obj : objects) {
        obj.textBaseAddr = currentTextAddr;
        currentTextAddr += obj.textSize;
        std::cout << "  " << obj.filename << " -> text base: 0x"
                  << std::hex << std::setfill('0') << std::setw(8) << obj.textBaseAddr
                  << " (boyut: " << std::dec << obj.textSize << " byte)" << std::endl;
    }

    currentDataAddr = currentTextAddr;
    // 4-byte hizala
    while (currentDataAddr % 4 != 0) currentDataAddr++;

    for (auto& obj : objects) {
        obj.dataBaseAddr = currentDataAddr;
        currentDataAddr += obj.dataSize;
    }

    int totalSize = currentDataAddr;
    std::cout << "  Toplam boyut: " << totalSize << " byte" << std::endl;

    // ===== ADIM 3: Global sembol tablosu olusturma =====
    std::cout << std::endl << "[3/5] Sembol tablosu olusturuluyor..." << std::endl;
    std::map<std::string, Symbol> globalSymbolTable;

    // Once tum GLOBAL sembolleri topla
    for (size_t fi = 0; fi < objects.size(); fi++) {
        for (auto& sym : objects[fi].symbols) {
            if (sym.binding == SYM_GLOBAL) {
                Symbol resolved = sym;
                if (sym.section == SEC_TEXT) {
                    resolved.address = sym.address + objects[fi].textBaseAddr;
                } else if (sym.section == SEC_DATA) {
                    resolved.address = sym.address + objects[fi].dataBaseAddr;
                }
                resolved.fileIndex = fi;

                if (globalSymbolTable.count(sym.name)) {
                    std::cerr << "UYARI: Coklu tanimlama: " << sym.name << std::endl;
                }
                globalSymbolTable[sym.name] = resolved;
                std::cout << "  GLOBAL: " << sym.name << " -> 0x"
                          << std::hex << std::setfill('0') << std::setw(8) << resolved.address
                          << std::dec << std::setfill(' ') << std::endl;
            }
        }
    }

    // Extern sembolleri cozumle
    bool hasUnresolved = false;
    for (size_t fi = 0; fi < objects.size(); fi++) {
        for (auto& sym : objects[fi].symbols) {
            if (sym.binding == SYM_EXTERN) {
                if (globalSymbolTable.count(sym.name)) {
                    std::cout << "  EXTERN " << sym.name << " -> cozumlendi (0x"
                              << std::hex << std::setfill('0') << std::setw(8)
                              << globalSymbolTable[sym.name].address
                              << ")" << std::dec << std::setfill(' ') << std::endl;
                } else {
                    std::cerr << "HATA: Cozumlenemeyen sembol: " << sym.name
                              << " (" << objects[fi].filename << ")" << std::endl;
                    hasUnresolved = true;
                }
            }
        }
    }

    if (hasUnresolved) {
        std::cerr << "Linkleme basarisiz: Cozumlenemeyen semboller var." << std::endl;
        return 1;
    }

    // ===== ADIM 4: Bellek olustur ve relocation uygula =====
    std::cout << std::endl << "[4/5] Relocation uygulanıyor..." << std::endl;
    uint8_t memory[MAX_MEMORY];
    memset(memory, 0, MAX_MEMORY);

    // Text section'lari bellege yaz
    for (auto& obj : objects) {
        for (size_t i = 0; i < obj.textWords.size(); i++) {
            int addr = obj.textBaseAddr + i * 4;
            uint32_t word = obj.textWords[i];
            memory[addr]     = word & 0xFF;
            memory[addr + 1] = (word >> 8) & 0xFF;
            memory[addr + 2] = (word >> 16) & 0xFF;
            memory[addr + 3] = (word >> 24) & 0xFF;
        }
    }

    // Data section'lari bellege yaz
    for (auto& obj : objects) {
        for (size_t i = 0; i < obj.dataWords.size(); i++) {
            int addr = obj.dataBaseAddr + i * 4;
            uint32_t word = obj.dataWords[i];
            memory[addr]     = word & 0xFF;
            memory[addr + 1] = (word >> 8) & 0xFF;
            memory[addr + 2] = (word >> 16) & 0xFF;
            memory[addr + 3] = (word >> 24) & 0xFF;
        }
    }

    // Relocation uygula
    for (auto& obj : objects) {
        for (auto& rel : obj.relocations) {
            int instrAddr = obj.textBaseAddr + rel.offset;

            // Hedef sembolun cozumlu adresini bul
            int targetAddr = 0;
            if (globalSymbolTable.count(rel.symbol)) {
                targetAddr = globalSymbolTable[rel.symbol].address;
            } else {
                std::cerr << "HATA: Relocation icin sembol bulunamadi: " << rel.symbol << std::endl;
                return 1;
            }

            // Mevcut instruction'i oku
            uint32_t inst = memory[instrAddr] | (memory[instrAddr + 1] << 8) |
                           (memory[instrAddr + 2] << 16) | (memory[instrAddr + 3] << 24);

            int offset = targetAddr - instrAddr;

            std::cout << "  " << rel.symbol << " @ 0x"
                      << std::hex << std::setfill('0') << std::setw(8) << instrAddr
                      << " -> 0x" << std::setw(8) << targetAddr
                      << " (offset: " << std::dec << offset << ")"
                      << std::setfill(' ') << std::endl;

            // Instruction'in opcode/rd/rs kismini koru, immediate'i degistir
            uint32_t baseMask = 0;
            uint32_t newImm = 0;

            switch (rel.type) {
                case R_RISCV_JAL:
                    // J-type: opcode ve rd'yi koru (bits 11:0)
                    baseMask = inst & 0x00000FFF;
                    newImm = encodeJImm(offset);
                    inst = baseMask | newImm;
                    break;

                case R_RISCV_BRANCH:
                    // B-type: opcode, funct3, rs1, rs2'yi koru
                    baseMask = inst & 0x01FFF07F; // bits that are not immediate
                    // Aslinda B-type'da immediate bitleri dagitilmis
                    // Mask: bit[31], bits[30:25], bits[11:8], bit[7] immediate
                    // Koru: bits[24:20]=rs2, bits[19:15]=rs1, bits[14:12]=funct3, bits[6:0]=opcode
                    baseMask = (inst & 0x01F00000) | (inst & 0x000F8000) | (inst & 0x00007000) | (inst & 0x0000007F);
                    newImm = encodeBImm(offset);
                    inst = baseMask | newImm;
                    break;

                case R_RISCV_HI20:
                    // U-type: rd ve opcode'u koru
                    baseMask = inst & 0x00000FFF;
                    inst = baseMask | (targetAddr & 0xFFFFF000);
                    break;

                case R_RISCV_LO12_I:
                    // I-type: rs1, funct3, rd, opcode koru
                    baseMask = inst & 0x000FFFFF;
                    inst = baseMask | ((targetAddr & 0xFFF) << 20);
                    break;

                case R_RISCV_LO12_S:
                    // S-type: rs2, rs1, funct3, opcode koru
                    baseMask = inst & 0x01FFF07F;
                    inst = baseMask | ((targetAddr & 0xFE0) << 20) | ((targetAddr & 0x1F) << 7);
                    break;
            }

            // Geri yaz
            memory[instrAddr]     = inst & 0xFF;
            memory[instrAddr + 1] = (inst >> 8) & 0xFF;
            memory[instrAddr + 2] = (inst >> 16) & 0xFF;
            memory[instrAddr + 3] = (inst >> 24) & 0xFF;
        }
    }

    // ===== ADIM 5: HEX ciktisi =====
    std::cout << std::endl << "[5/5] HEX ciktisi olusturuluyor..." << std::endl;

    // firmware.hex - Gowin BRAM initialization formati ($readmemh uyumlu)
    std::ofstream hexFile(outputFile);
    if (!hexFile.is_open()) {
        std::cerr << "HATA: Cikti dosyasi acilamadi: " << outputFile << std::endl;
        return 1;
    }

    // 4-byte hizali cikti
    int outputWords = (totalSize + 3) / 4;
    // Minimum 2048 word (8KB BRAM)
    if (outputWords < 2048) outputWords = 2048;

    for (int i = 0; i < outputWords; i++) {
        int addr = i * 4;
        uint32_t word = memory[addr] | (memory[addr + 1] << 8) |
                       (memory[addr + 2] << 16) | (memory[addr + 3] << 24);
        hexFile << std::hex << std::setfill('0') << std::setw(8) << word << std::endl;
    }
    hexFile.close();

    std::cout << "  Cikti: " << outputFile << " (" << outputWords << " word)" << std::endl;

    // Bellek haritasi ciktisi
    std::cout << std::endl << "========================================" << std::endl;
    std::cout << "  Bellek Haritasi" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "  .text : 0x00000000 - 0x" << std::hex << std::setfill('0')
              << std::setw(8) << currentTextAddr << std::endl;
    if (currentDataAddr > currentTextAddr) {
        std::cout << "  .data : 0x" << std::setw(8) << currentTextAddr
                  << " - 0x" << std::setw(8) << currentDataAddr << std::endl;
    }
    std::cout << std::dec << std::setfill(' ') << std::endl;

    // Disassembly ciktisi
    std::cout << "========================================" << std::endl;
    std::cout << "  Linkli Makine Kodu" << std::endl;
    std::cout << "========================================" << std::endl;
    for (int i = 0; i < totalSize; i += 4) {
        uint32_t word = memory[i] | (memory[i + 1] << 8) |
                       (memory[i + 2] << 16) | (memory[i + 3] << 24);
        std::cout << "0x" << std::hex << std::setfill('0') << std::setw(4) << i
                  << ":  0x" << std::setw(8) << word << std::dec << std::setfill(' ') << std::endl;
    }

    std::cout << std::endl << "Linkleme tamamlandi." << std::endl;
    return 0;
}
