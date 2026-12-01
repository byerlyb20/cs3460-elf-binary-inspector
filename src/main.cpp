#include "file_buffer.h"
#include "elf_inspector.h"
#include <exception>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Got " << argc - 1 << " arguments, expected 1.\n";
        return 1;
    }
    try {
        FileBuffer file(argv[1]);
        auto binary = ElfBinaryReader{}.read(file.bytes());
        auto resolver = SectionNameResolverFactory{}.create(binary);
        // Resolve all names before producing any report, so malformed names fail cleanly.
        for (const auto& section : binary.sections) section.get_name(file.bytes(), *resolver);
        std::cout << "File: " << argv[1] << '\n';
        ElfBinaryPrinter{}.print(binary, file.bytes(), *resolver);
    } catch (const std::exception& e) {
        std::cerr << "Reading ELF file failed with exception:\n\n" << e.what() << '\n';
        return 1;
    }
    return 0;
}
