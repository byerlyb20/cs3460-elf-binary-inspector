#include "file_buffer.h"
#include <fstream>
    
FileBuffer::FileBuffer(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file");
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    if (size < 0) throw std::runtime_error("Could not determine file size");
    data_.resize(static_cast<std::size_t>(size));
    if (size && !file.read(reinterpret_cast<char*>(data_.data()), size))
        throw std::runtime_error("Could not read file");
}

std::span<const std::byte> FileBuffer::bytes() { return {data_.data(), data_.size()}; }
