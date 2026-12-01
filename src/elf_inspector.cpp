#include "elf_inspector.h"
#include "elf.h"
#include "binary_reader.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace {
template<class T> T read_raw(std::span<const std::byte> file, std::size_t offset) {
    T raw{};
    std::memcpy(&raw, file.data() + offset, sizeof(raw));
    return raw;
}
void check_table(std::span<const std::byte> file, std::uint64_t offset,
                 std::size_t count, std::size_t stride, std::size_t expected, const char* error) {
    if (offset > file.size() || (count && stride != expected) ||
        (!count && stride != 0 && stride != expected) ||
        (count && count > (file.size() - static_cast<std::size_t>(offset)) / stride))
        throw std::runtime_error(error);
}
std::span<const std::byte> checked_body(std::span<const std::byte> file, std::uint64_t offset, std::uint64_t size) {
    if (offset > file.size() || size > file.size() - offset)
        throw std::runtime_error("Invalid data range");
    return file.subspan(static_cast<std::size_t>(offset), static_cast<std::size_t>(size));
}
}
std::span<const std::byte> Section::body(std::span<const std::byte> file) const { return checked_body(file, offset, size); }
std::span<const std::byte> Segment::file_body(std::span<const std::byte> file) const { return checked_body(file, offset, file_size); }
std::string Section::get_name(std::span<const std::byte> file, const ISectionNameResolver& resolver) const {
    if (!cached_name_) cached_name_ = resolver.name_at(file, name_offset);
    return *cached_name_;
}
std::string_view SectionHeaderStringTable::name_at(std::span<const std::byte> file, std::uint32_t offset) const {
    auto bytes = section_->body(file);
    if (offset >= bytes.size()) throw std::runtime_error("Invalid section-name offset");
    auto start = bytes.begin() + offset;
    auto end = std::find(start, bytes.end(), std::byte{0});
    if (end == bytes.end()) throw std::runtime_error("Unterminated section name");
    return {reinterpret_cast<const char*>(&*start), static_cast<std::size_t>(end - start)};
}
std::string_view EmptySectionNameResolver::name_at(std::span<const std::byte>, std::uint32_t) const { return {}; }
std::unique_ptr<ISectionNameResolver> SectionNameResolverFactory::create(const ElfBinary& binary) const {
    if (binary.header.section_name_table_index == SHN_UNDEF) return std::make_unique<EmptySectionNameResolver>();
    if (binary.header.section_name_table_index >= binary.sections.size()) throw std::runtime_error("Invalid section name table index");
    return std::make_unique<SectionHeaderStringTable>(binary.sections[binary.header.section_name_table_index]);
}
ElfHeader ElfHeaderReader::read(std::span<const std::byte> file) const {
    if (file.size() < sizeof(Elf64_Ehdr)) throw std::runtime_error("Invalid/truncated input");
    auto raw = read_raw<Elf64_Ehdr>(file, 0);
    if (raw.e_ident[EI_MAG0] != ELFMAG0 || raw.e_ident[EI_MAG1] != ELFMAG1 || raw.e_ident[EI_MAG2] != ELFMAG2 || raw.e_ident[EI_MAG3] != ELFMAG3)
        throw std::runtime_error("Not an ELF file");
    if (raw.e_ident[EI_CLASS] != ELFCLASS64 || raw.e_ident[EI_DATA] != ELFDATA2LSB || raw.e_ident[EI_VERSION] != EV_CURRENT || raw.e_version != EV_CURRENT || raw.e_machine != EM_X86_64)
        throw std::runtime_error("Unsupported ELF target");
    return {raw.e_type, raw.e_entry, raw.e_phoff, raw.e_phentsize, raw.e_phnum, raw.e_shoff, raw.e_shentsize, raw.e_shnum, raw.e_shstrndx};
}
std::vector<Section> SectionTableReader::read(std::span<const std::byte> file, const ElfHeader& h) const {
    check_table(file, h.section_header_offset, h.section_header_count, h.section_header_entry_size, sizeof(Elf64_Shdr), "Invalid section header table");
    if (h.section_name_table_index != SHN_UNDEF && h.section_name_table_index >= h.section_header_count)
        throw std::runtime_error("Invalid section name table index");
    std::vector<Section> sections;
    for (std::size_t i = 0; i < h.section_header_count; ++i) {
        auto raw = read_raw<Elf64_Shdr>(file, static_cast<std::size_t>(h.section_header_offset) + i * h.section_header_entry_size);
        if (raw.sh_type != SHT_NULL && raw.sh_type != SHT_NOBITS && raw.sh_size && !in_range(raw.sh_offset, raw.sh_size, file.size()))
            throw std::runtime_error("Invalid section data range");
        if (i == h.section_name_table_index && i != SHN_UNDEF && raw.sh_type != SHT_STRTAB)
            throw std::runtime_error("Invalid section type for section name table");
        Section s; s.index = static_cast<std::uint32_t>(i); s.name_offset = raw.sh_name; s.offset = raw.sh_offset; s.size = raw.sh_size;
        sections.push_back(s);
    }
    return sections;
}
std::vector<Segment> ProgramHeaderTableReader::read(std::span<const std::byte> file, const ElfHeader& h) const {
    check_table(file, h.program_header_offset, h.program_header_count, h.program_header_entry_size, sizeof(Elf64_Phdr), "Invalid program header table");
    std::vector<Segment> segments;
    for (std::size_t i = 0; i < h.program_header_count; ++i) {
        auto raw = read_raw<Elf64_Phdr>(file, static_cast<std::size_t>(h.program_header_offset) + i * h.program_header_entry_size);
        if (raw.p_type != PT_NULL && raw.p_filesz && !in_range(raw.p_offset, raw.p_filesz, file.size()))
            throw std::runtime_error("Invalid segment data range");
        segments.push_back({static_cast<std::uint32_t>(i), raw.p_type, raw.p_flags, raw.p_offset, raw.p_vaddr, raw.p_filesz, raw.p_memsz, raw.p_align});
    }
    return segments;
}
ElfBinary ElfBinaryReader::read(std::span<const std::byte> file) const {
    ElfBinary result;
    result.header = ElfHeaderReader{}.read(file);
    result.sections = SectionTableReader{}.read(file, result.header);
    result.segments = ProgramHeaderTableReader{}.read(file, result.header);
    return result;
}
