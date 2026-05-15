#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include <string>
#include <map>
#include <vector>

enum SymbolBinding { SYM_LOCAL, SYM_GLOBAL, SYM_EXTERN };
enum SymbolSection { SEC_TEXT, SEC_DATA, SEC_UNDEF };

struct Symbol {
    std::string name;
    int address;
    SymbolBinding binding;
    SymbolSection section;
};

class SymbolTable {
public:
    std::map<std::string, Symbol> table;

    void addSymbol(const std::string& label, int address,
                   SymbolBinding binding = SYM_LOCAL,
                   SymbolSection section = SEC_TEXT) {
        Symbol sym;
        sym.name = label;
        sym.address = address;
        sym.binding = binding;
        sym.section = section;
        table[label] = sym;
    }

    int getAddress(const std::string& label) {
        return table[label].address;
    }

    bool exists(const std::string& label) {
        return table.find(label) != table.end();
    }

    Symbol& getSymbol(const std::string& label) {
        return table[label];
    }

    void setGlobal(const std::string& label) {
        if (table.find(label) != table.end()) {
            table[label].binding = SYM_GLOBAL;
        } else {
            // Henuz tanimlanmamis, placeholder ekle
            Symbol sym;
            sym.name = label;
            sym.address = 0;
            sym.binding = SYM_GLOBAL;
            sym.section = SEC_TEXT;
            table[label] = sym;
        }
    }

    void setExtern(const std::string& label) {
        Symbol sym;
        sym.name = label;
        sym.address = 0;
        sym.binding = SYM_EXTERN;
        sym.section = SEC_UNDEF;
        table[label] = sym;
    }
};

#endif
