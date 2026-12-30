#pragma once

#include <file/stream/base_file.h>

namespace fm
{
    class FileStream : public BaseFile
    {
    public:
        FileStream() = default;

        FileStream(const FileStream& file) = delete;

        FileStream& operator=(const FileStream& file) = delete;

        bool EndOfFile(uint64_t position) override;

        EFileError Read(void* p_buffer, uint64_t byte_size, uint64_t start) override;

        EFileError Write(const void* buffer, uint64_t byte_size, uint64_t start) override;

        EFileError Create(const char* filepath, uint64_t byte_size) override;
    };
} // namespace fm
