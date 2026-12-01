#ifndef ELF_DTYPES_H
#define ELF_DTYPES_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

class ISectionNameResolver;
struct ElfHeader {
    std::uint16_t type{};
    std::uint64_t entry{}, program_header_offset{};
    std::uint16_t program_header_entry_size{}, program_header_count{};
    std::uint64_t section_header_offset{};
    std::uint16_t section_header_entry_size{}, section_header_count{}, section_name_table_index{};
};
struct Section {
    std::uint32_t index{}, name_offset{};
    std::uint64_t offset{}, size{};
    std::span<const std::byte> body(std::span<const std::byte> file) const;
    std::string get_name(std::span<const std::byte> file, const ISectionNameResolver& resolver) const;
private:
    mutable std::optional<std::string> cached_name_;
};
struct Segment {
    std::uint32_t index{}, type{}, flags{};
    std::uint64_t offset{}, virtual_address{}, file_size{}, memory_size{}, alignment{};
    std::span<const std::byte> file_body(std::span<const std::byte> file) const;
};
struct ElfBinary {
    ElfHeader header;
    std::vector<Section> sections;
    std::vector<Segment> segments;
};
#endif
