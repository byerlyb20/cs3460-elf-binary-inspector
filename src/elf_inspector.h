#ifndef ELF_INSPECTOR_H
#define ELF_INSPECTOR_H
#include "elf_dtypes.h"
#include <memory>
#include <ostream>

class ISectionNameResolver {
public:
    virtual ~ISectionNameResolver() = default;
    virtual std::string_view name_at(std::span<const std::byte> file, std::uint32_t offset) const = 0;
};
class SectionHeaderStringTable : public ISectionNameResolver {
public:
    explicit SectionHeaderStringTable(const Section& section) : section_(&section) {}
    std::string_view name_at(std::span<const std::byte> file, std::uint32_t offset) const override;
private:
    const Section* section_;
};
class EmptySectionNameResolver : public ISectionNameResolver {
public:
    std::string_view name_at(std::span<const std::byte>, std::uint32_t) const override;
};
class SectionNameResolverFactory {
public:
    std::unique_ptr<ISectionNameResolver> create(const ElfBinary& binary) const;
};
class ElfHeaderReader {
public:
    ElfHeader read(std::span<const std::byte> file) const;
};
class SectionTableReader {
public:
    std::vector<Section> read(std::span<const std::byte> file, const ElfHeader& header) const;
};
class ProgramHeaderTableReader {
public:
    std::vector<Segment> read(std::span<const std::byte> file, const ElfHeader& header) const;
};
class ElfBinaryReader {
public:
    ElfBinary read(std::span<const std::byte> file) const;
};
class ElfBinaryPrinter {
public:
    void print(const ElfBinary& elf, std::span<const std::byte> file,
               const ISectionNameResolver& resolver) const;
};
#endif
