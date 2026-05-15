#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <cctype>

// trim function
std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, last - first + 1);
}

struct Instruction {
    std::string label;
    std::string opcode;
    std::vector<std::string> operands;
    int address;
    bool isDirective;
};

// toUpperCase
std::string toUpper(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::toupper);
    return result;
}

Instruction parseLine(std::string line) {
    Instruction inst;
    inst.address = 0;
    inst.isDirective = false;

    // yorumlari sil
    size_t comment = line.find("#");
    if (comment != std::string::npos)
        line = line.substr(0, comment);

    // semicolon yorumlari
    size_t semi = line.find(";");
    if (semi != std::string::npos)
        line = line.substr(0, semi);

    line = trim(line);
    if (line.empty()) return inst;

    // label kontrolu
    size_t colon = line.find(":");
    if (colon != std::string::npos) {
        inst.label = trim(line.substr(0, colon));
        line = trim(line.substr(colon + 1));
    }

    if (line.empty()) return inst;

    // direktif kontrolu
    if (line[0] == '.') {
        inst.isDirective = true;
    }

    // opcode ve operandlari ayir
    std::stringstream ss(line);
    ss >> inst.opcode;

    // opcode'u buyuk harfe cevir (direktif degilse)
    if (!inst.isDirective) {
        inst.opcode = toUpper(inst.opcode);
    }

    // kalan kismi al
    std::string rest;
    std::getline(ss, rest);
    rest = trim(rest);

    // operandlari virgul ile ayir
    if (!rest.empty()) {
        std::stringstream ss2(rest);
        std::string operand;
        while (std::getline(ss2, operand, ',')) {
            operand = trim(operand);
            if (!operand.empty())
                inst.operands.push_back(operand);
        }
    }

    return inst;
}

#endif
