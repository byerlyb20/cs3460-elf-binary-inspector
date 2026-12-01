#include "elf_inspector.h"
#include "elf.h"
#include <format>
#include <iostream>

std::string elf_type_text(uint32_t type) {
    switch (type) {
        case ET_NONE:
        return "NONE";
        case ET_REL:
        return "REL";
        case ET_EXEC:
        return "EXEC";
        case ET_DYN:
        return "DYN";
        case ET_CORE:
        return "CORE";
        case ET_NUM:
        return "NUM";
    }
    return std::format("0x{:x}", type);
}

std::string permission_text(std::uint32_t flags) {
    std::string text = "---";
    if ((flags & PF_R) != 0) text[0] = 'R';
    if ((flags & PF_W) != 0) text[1] = 'W';
    if ((flags & PF_X) != 0) text[2] = 'X';
    return text;
}

std::string pheader_type_text(uint32_t type) {
    switch (type) {
        case PT_NULL:
        return "NULL      ";
        case PT_LOAD:
        return "LOAD      ";
        case PT_DYNAMIC:
        return "DYNAMIC   ";
        case PT_INTERP:
        return "INTERP    ";
        case PT_NOTE:
        return "NOTE      ";
        case PT_PHDR:
        return "PHDR      ";
        case PT_TLS:
        return "TLS       ";
    }
    return std::format("0x{:08x}", type);
}

void ElfBinaryPrinter::print(const ElfBinary& elf, std::span<const std::byte> file, const ISectionNameResolver& resolver) const {
    const auto& header = elf.header;
    const auto& sections = elf.sections;
    const auto& segments = elf.segments;
    std::cout << std::format(R"(ELF64 | little-endian | x86-64 | {} | Entry: 0x{:06x}
Program headers: offset=0x{:06x}, entry_size={}, count={}
Section headers: offset=0x{:06x}, entry_size={}, count={}

)",
        elf_type_text(header.type),
        header.entry,
        header.program_header_offset,
        header.program_header_entry_size,
        header.program_header_count,
        header.section_header_offset,
        header.section_header_entry_size,
        header.section_header_count
    );
    std::cout << "Sections\nINDEX   NAME            OFFSET        SIZE_BYTES\n";

    for (const Section& item: sections) {
        std::cout << std::format("{:<3}     {:<16}0x{:06x}      {}\n",
            item.index,
            item.get_name(file, resolver),
            item.offset,
            item.size
        );
    }

    std::cout << "\nProgram headers\nIDX   TYPE            OFFSET      VADDR      FILE_B    MEM_B   R/W/X   ALIGN\n";

    for (const Segment& item: segments) {
        std::cout << std::format("{:<3}   {}      0x{:06x}    0x{:06x}   {:<4}      {:<4}    {}     0x{:06x}\n",
            item.index,
            pheader_type_text(item.type),
            item.offset,
            item.virtual_address,
            item.file_size,
            item.memory_size, 
            permission_text(item.flags),
            item.alignment
        );
    }

}

