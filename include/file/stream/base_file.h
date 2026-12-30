#pragma once

#include <cstdint>
#include <cstdio>
#include <map>

#include <file/file_error.h>

namespace fm
{
    enum class EFileMode : uint32_t
    {
        READ,
        WRITE,
        READ_AND_WRITE,
        CLEAR_AND_WRITE,
    };

    inline const std::map<EFileMode, const char*> MODE = {
        { EFileMode::READ, "rb" },
        { EFileMode::WRITE, "ab" },
        { EFileMode::READ_AND_WRITE, "rb+" },
        { EFileMode::CLEAR_AND_WRITE, "wb+" },
    };

    class BaseFile
    {
    protected:
        const char* mp_filepath = "";
        EFileMode m_mode        = EFileMode::READ;
        std::FILE* mp_file      = nullptr;

        EFileError Seek(uint64_t position, int origin = SEEK_SET) const;

    public:
        BaseFile() = default;

        BaseFile(const char* filepath, EFileMode mode);

        virtual ~BaseFile() = default;

        [[nodiscard]] bool IsOpen() const { return mp_file != nullptr; }

        virtual EFileError Open(const char* filepath, EFileMode mode);

        virtual EFileError Close();

        virtual bool EndOfFile(uint64_t position) = 0;

        virtual EFileError Read(void* p_buffer, uint64_t byte_size, uint64_t start) = 0;

        virtual EFileError Write(const void* buffer, uint64_t byte_size, uint64_t start) = 0;

        virtual EFileError Create(const char* filepath, uint64_t byte_size) = 0;

        [[nodiscard]] virtual uint64_t GetFileByteSize() const;
    };
} // namespace fm
