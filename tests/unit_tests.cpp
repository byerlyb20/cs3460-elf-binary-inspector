#include "elf_inspector.h"
#include "file_buffer.h"
#include "binary_reader.h"
#include "elf.h"
#include <gtest/gtest.h>
#include <stdexcept>

class ElfInspectorTest : public ::testing::Test {
protected:
    FileBuffer file{SAMPLE_ELF_PATH};
};

TEST_F(ElfInspectorTest, ReadsHeaderAndTables) {
    auto bytes = file.bytes();
    auto header = ElfHeaderReader{}.read(bytes);
    auto sections = SectionTableReader{}.read(bytes, header);
    auto segments = ProgramHeaderTableReader{}.read(bytes, header);
    EXPECT_EQ(header.section_header_count, 14);
    ASSERT_EQ(sections.size(), 14);
    EXPECT_EQ(header.program_header_count, 9);
    ASSERT_EQ(segments.size(), 9);
    EXPECT_EQ(segments[0].type, PT_PHDR);
    EXPECT_EQ(segments[0].offset, 0x40);
    EXPECT_EQ(sections[1].body(bytes).size(), 28);
    EXPECT_EQ(segments[0].file_body(bytes).size(), 504);
}

TEST_F(ElfInspectorTest, ChecksRangeBoundaries) {
    auto bytes = file.bytes();
    EXPECT_TRUE(in_range(bytes.size(), 0, bytes.size()));
    EXPECT_FALSE(in_range(bytes.size(), 1, bytes.size()));
}

TEST_F(ElfInspectorTest, ResolvesNamesWithBothStrategies) {
    auto bytes = file.bytes();
    auto binary = ElfBinaryReader{}.read(bytes);
    auto resolver = SectionNameResolverFactory{}.create(binary);
    ASSERT_GT(binary.sections.size(), 1);
    EXPECT_EQ(binary.sections[1].get_name(bytes, *resolver), ".interp");
    EmptySectionNameResolver empty;
    EXPECT_TRUE(empty.name_at(bytes, 999).empty());
    binary.header.section_name_table_index = SHN_UNDEF;
    auto empty_resolver = SectionNameResolverFactory{}.create(binary);
    for (const auto& section : SectionTableReader{}.read(bytes, binary.header))
        EXPECT_TRUE(section.get_name(bytes, *empty_resolver).empty());
}

TEST_F(ElfInspectorTest, RejectsTruncatedHeader) {
    EXPECT_THROW(ElfHeaderReader{}.read(file.bytes().first(10)), std::runtime_error);
}

namespace {
// Patch little-endian ELF fields without relying on host structure alignment.
void put(std::vector<std::byte>& data, std::size_t offset, std::uint64_t value, std::size_t width) {
    for (std::size_t i = 0; i < width; ++i)
        data.at(offset + i) = std::byte((value >> (i * 8)) & 0xff);
}
std::vector<std::byte> copy_bytes(std::span<const std::byte> bytes) {
    return {bytes.begin(), bytes.end()};
}
}

TEST_F(ElfInspectorTest, RejectsInvalidIdentityAndTarget) {
    auto bytes = file.bytes();
    // ELF identity, class, byte order, identity version, header version, machine.
    struct Change { std::size_t offset; std::uint64_t value; std::size_t width; };
    for (auto change : {Change{0, 0, 1}, {4, 1, 1}, {5, 2, 1}, {6, 0, 1}, {20, 0, 4}, {18, 3, 2}}) {
        SCOPED_TRACE(change.offset);
        auto data = copy_bytes(bytes);
        put(data, change.offset, change.value, change.width);
        EXPECT_THROW(ElfHeaderReader{}.read(data), std::runtime_error);
    }
}

TEST_F(ElfInspectorTest, RejectsInvalidSectionTablesAndDataRanges) {
    auto bytes = file.bytes();
    const auto header = ElfHeaderReader{}.read(bytes);
    auto bad = header;
    bad.section_header_offset = bytes.size() + 1;
    EXPECT_THROW(SectionTableReader{}.read(bytes, bad), std::runtime_error);
    bad = header; bad.section_header_count = 65535;
    EXPECT_THROW(SectionTableReader{}.read(bytes, bad), std::runtime_error);
    bad = header; bad.section_header_entry_size = 1;
    EXPECT_THROW(SectionTableReader{}.read(bytes, bad), std::runtime_error);
    auto data = copy_bytes(bytes);
    put(data, header.section_header_offset + sizeof(Elf64_Shdr) + 24, bytes.size() + 1, 8);
    EXPECT_THROW(SectionTableReader{}.read(data, header), std::runtime_error);
}

TEST_F(ElfInspectorTest, RejectsInvalidNameTableAndNames) {
    auto bytes = file.bytes();
    auto header = ElfHeaderReader{}.read(bytes);
    auto bad = header; bad.section_name_table_index = 100;
    EXPECT_THROW(SectionTableReader{}.read(bytes, bad), std::runtime_error);
    auto data = copy_bytes(bytes);
    const auto name_header = header.section_header_offset + header.section_name_table_index * sizeof(Elf64_Shdr);
    put(data, name_header + 4, SHT_PROGBITS, 4);
    EXPECT_THROW(SectionTableReader{}.read(data, header), std::runtime_error);
    auto binary = ElfBinaryReader{}.read(bytes);
    auto resolver = SectionNameResolverFactory{}.create(binary);
    const auto& table = binary.sections[header.section_name_table_index];
    EXPECT_THROW(resolver->name_at(bytes, static_cast<std::uint32_t>(table.size)), std::runtime_error);
    data = copy_bytes(bytes);
    data.at(table.offset + table.size - 1) = std::byte{'x'};
    EXPECT_THROW(resolver->name_at(data, static_cast<std::uint32_t>(table.size - 1)), std::runtime_error);
}

TEST_F(ElfInspectorTest, ChecksProgramTableAndDataRanges) {
    auto bytes = file.bytes();
    auto header = ElfHeaderReader{}.read(bytes);
    auto bad = header; bad.program_header_offset = bytes.size() + 1;
    EXPECT_THROW(ProgramHeaderTableReader{}.read(bytes, bad), std::runtime_error);
    bad = header; bad.program_header_count = 65535;
    EXPECT_THROW(ProgramHeaderTableReader{}.read(bytes, bad), std::runtime_error);
    bad = header; bad.program_header_entry_size = 1;
    EXPECT_THROW(ProgramHeaderTableReader{}.read(bytes, bad), std::runtime_error);
    bad.program_header_entry_size = 0;
    EXPECT_THROW(ProgramHeaderTableReader{}.read(bytes, bad), std::runtime_error);
    auto data = copy_bytes(bytes);
    put(data, header.program_header_offset + 8, bytes.size() + 1, 8);
    EXPECT_THROW(ProgramHeaderTableReader{}.read(data, header), std::runtime_error);
    header.program_header_count = 0; header.program_header_entry_size = 0;
    EXPECT_TRUE(ProgramHeaderTableReader{}.read(bytes, header).empty());
}

TEST_F(ElfInspectorTest, RejectsRangesThatCrossFileEndOrOverflow) {
    auto bytes = file.bytes();
    auto header = ElfHeaderReader{}.read(bytes);
    const auto section_offset = header.section_header_offset + sizeof(Elf64_Shdr);
    const auto program_offset = header.program_header_offset;
    for (auto offset : {static_cast<std::uint64_t>(bytes.size() - 1), UINT64_MAX}) {
        SCOPED_TRACE(offset);
        auto data = copy_bytes(bytes);
        put(data, section_offset + 24, offset, 8);
        put(data, section_offset + 32, 2, 8);
        EXPECT_THROW(SectionTableReader{}.read(data, header), std::runtime_error);
        data = copy_bytes(bytes);
        put(data, program_offset + 8, offset, 8);
        put(data, program_offset + 32, 2, 8);
        EXPECT_THROW(ProgramHeaderTableReader{}.read(data, header), std::runtime_error);
    }
    EXPECT_TRUE(in_range(bytes.size() - 1, 1, bytes.size()));
    EXPECT_FALSE(in_range(bytes.size() - 1, 2, bytes.size()));
    EXPECT_FALSE(in_range(SIZE_MAX, 2, bytes.size()));
}

TEST_F(ElfInspectorTest, ChecksExactTableBoundaries) {
    auto bytes = file.bytes();
    auto header = ElfHeaderReader{}.read(bytes);
    const auto section_end = header.section_header_offset + header.section_header_count * header.section_header_entry_size;
    const auto program_end = header.program_header_offset + header.program_header_count * header.program_header_entry_size;
    // Ignore the string-table index and program data ranges when truncating the sample.
    auto sections_header = header;
    sections_header.section_name_table_index = SHN_UNDEF;
    EXPECT_NO_THROW(SectionTableReader{}.read(bytes.first(section_end), sections_header));
    EXPECT_THROW(SectionTableReader{}.read(bytes.first(section_end - 1), sections_header), std::runtime_error);
    auto data = copy_bytes(bytes.first(program_end));
    for (std::size_t i = 0; i < header.program_header_count; ++i)
        put(data, header.program_header_offset + i * sizeof(Elf64_Phdr), PT_NULL, 4);
    EXPECT_NO_THROW(ProgramHeaderTableReader{}.read(data, header));
    data.pop_back();
    EXPECT_THROW(ProgramHeaderTableReader{}.read(data, header), std::runtime_error);
}

TEST_F(ElfInspectorTest, AcceptsSectionsAndSegmentsWithoutFileBackedData) {
    auto bytes = file.bytes();
    auto header = ElfHeaderReader{}.read(bytes);
    auto data = copy_bytes(bytes);
    const auto section_offset = header.section_header_offset + sizeof(Elf64_Shdr);
    for (auto type : {SHT_NULL, SHT_NOBITS}) {
        SCOPED_TRACE(type);
        put(data, section_offset + 4, type, 4);
        put(data, section_offset + 24, UINT64_MAX, 8);
        put(data, section_offset + 32, 10, 8);
        EXPECT_NO_THROW(SectionTableReader{}.read(data, header));
    }
    put(data, section_offset + 4, SHT_PROGBITS, 4);
    put(data, section_offset + 32, 0, 8);
    EXPECT_NO_THROW(SectionTableReader{}.read(data, header));
    const auto program_offset = header.program_header_offset;
    put(data, program_offset, PT_NULL, 4);
    put(data, program_offset + 8, UINT64_MAX, 8);
    put(data, program_offset + 32, 10, 8);
    EXPECT_NO_THROW(ProgramHeaderTableReader{}.read(data, header));
    put(data, program_offset, PT_LOAD, 4);
    put(data, program_offset + 32, 0, 8);
    EXPECT_NO_THROW(ProgramHeaderTableReader{}.read(data, header));
}

TEST_F(ElfInspectorTest, ReadsRepresentativeModelFields) {
    auto binary = ElfBinaryReader{}.read(file.bytes());
    ASSERT_GT(binary.sections.size(), 1);
    ASSERT_GT(binary.segments.size(), 3);
    const auto& section = binary.sections[1];
    EXPECT_EQ(section.index, 1);
    EXPECT_EQ(section.offset, 0x238);
    EXPECT_EQ(section.size, 28);
    auto resolver = SectionNameResolverFactory{}.create(binary);
    EXPECT_EQ(section.get_name(file.bytes(), *resolver), ".interp");
    const auto& segment = binary.segments[3];
    EXPECT_EQ(segment.index, 3);
    EXPECT_EQ(segment.type, PT_LOAD);
    EXPECT_EQ(segment.flags, PF_R | PF_X);
    EXPECT_EQ(segment.offset, 0x2f0);
    EXPECT_EQ(segment.virtual_address, 0x12f0);
    EXPECT_EQ(segment.file_size, 18);
    EXPECT_EQ(segment.memory_size, 18);
    EXPECT_EQ(segment.alignment, 0x1000);
}
