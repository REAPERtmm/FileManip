#pragma once

#include <file/stream/base_file.h>

namespace fm
{
    class FileBuffer : public BaseFile
    {
        uint8_t* mp_buffer    = nullptr;
        uint64_t m_bufferSize = 0;

        void ResizeBuffer(uint64_t size);

        void ClearBuffer();

    public:
        FileBuffer() = default;

        ~FileBuffer() override;

        FileBuffer(const FileBuffer& file) = delete;

        FileBuffer& operator=(const FileBuffer& file) = delete;

        [[nodiscard]] uint8_t* Data() const { return mp_buffer; }

        [[nodiscard]] uint64_t GetFileByteSize() const override;

        EFileError Open(const char* filepath, EFileMode mode) override;

        EFileError Close() override;

        bool EndOfFile(uint64_t position) override;

        EFileError Read(void* p_buffer, uint64_t byte_size, uint64_t start) override;

        EFileError Write(const void* buffer, uint64_t byte_size, uint64_t start) override;

        EFileError Create(const char* filepath, uint64_t byte_size) override;
    };
} // namespace fm
