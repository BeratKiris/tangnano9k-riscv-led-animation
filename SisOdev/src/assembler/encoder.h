#ifndef ENCODER_H
#define ENCODER_H

#include "opcode_table.h"
#include <cstdint>

uint32_t encodeR(int funct7, int rs2, int rs1, int funct3, int rd, int opcode) {
    uint32_t inst = 0;
    inst |= (funct7 << 25);
    inst |= (rs2 << 20);
    inst |= (rs1 << 15);
    inst |= (funct3 << 12);
    inst |= (rd << 7);
    inst |= opcode;
    return inst;
}

uint32_t encodeI(int imm, int rs1, int funct3, int rd, int opcode) {
    uint32_t inst = 0;
    inst |= ((imm & 0xFFF) << 20);
    inst |= (rs1 << 15);
    inst |= (funct3 << 12);
    inst |= (rd << 7);
    inst |= opcode;
    return inst;
}

uint32_t encodeS(int imm, int rs2, int rs1, int funct3, int opcode) {
    uint32_t inst = 0;
    inst |= ((imm & 0xFE0) << 20);
    inst |= (rs2 << 20);
    inst |= (rs1 << 15);
    inst |= (funct3 << 12);
    inst |= ((imm & 0x1F) << 7);
    inst |= opcode;
    return inst;
}

uint32_t encodeB(int imm, int rs2, int rs1, int funct3, int opcode) {
    uint32_t inst = 0;
    inst |= ((imm & 0x1000) << 19);
    inst |= ((imm & 0x7E0) << 20);
    inst |= (rs2 << 20);
    inst |= (rs1 << 15);
    inst |= (funct3 << 12);
    inst |= ((imm & 0x1E) << 7);
    inst |= ((imm & 0x800) >> 4);
    inst |= opcode;
    return inst;
}

uint32_t encodeU(int imm, int rd, int opcode) {
    uint32_t inst = 0;
    inst |= (imm & 0xFFFFF000);
    inst |= (rd << 7);
    inst |= opcode;
    return inst;
}

uint32_t encodeJ(int imm, int rd, int opcode) {
    uint32_t inst = 0;
    inst |= ((imm & 0x100000) << 11);
    inst |= ((imm & 0x7FE) << 20);
    inst |= ((imm & 0x800) << 9);
    inst |= (imm & 0xFF000);
    inst |= (rd << 7);
    inst |= opcode;
    return inst;
}

#endif
