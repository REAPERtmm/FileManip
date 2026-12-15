#pragma once

#include <cstdint>
#include <iostream>
#include <map>
#include <cstring>


namespace fm
{

    enum class EFileError : uint32_t
    {
        OK,
        GENERAL_ERROR,
        INVALID_ARG   = EINVAL,
        INVALID_PATH  = ENOENT,
        ACCESS_DENIED = EACCES,
        FILE_EXIST    = EEXIST,
        NO_MEMORY     = ENOMEM,
        INVALID_DESC  = EBADF,
        FILE_NOT_OPENED,
        READ_ERROR,
        WRITE_ERROR,
        OUT_OF_BOUNDS,
        BUFFER_UNINITIALIZED,
    };

    enum class EFileMode : uint32_t
    {
        READ,
        WRITE,
        READ_AND_WRITE,
        CLEAR_AND_WRITE,
    };

    static const std::map<EFileMode, const char*> MODE = {
        { EFileMode::READ, "rb" },
        { EFileMode::WRITE, "ab" },
        { EFileMode::READ_AND_WRITE, "rb+" },
        { EFileMode::CLEAR_AND_WRITE, "wb+" },
    };

    static const std::map<EFileError, const char*> ERROR_MSG = {
        { EFileError::OK, "OK" },
        { EFileError::GENERAL_ERROR, "Unknown source of error..." },
        { EFileError::INVALID_ARG, "Arguments passed in function were invalid !" },
        { EFileError::INVALID_PATH, "Path used in arguments doesn't exist !" },
        { EFileError::ACCESS_DENIED, "Access has been denied !" },
        { EFileError::FILE_EXIST, "The file already exist !" },
        { EFileError::NO_MEMORY, "There were not enough memory ! (it's cooked bro delete the project)" },
        { EFileError::INVALID_DESC, "The descriptor were invalid !" },
        { EFileError::FILE_NOT_OPENED, "The file hasn't been opened yet !" },
        { EFileError::READ_ERROR, "Failed to read data in file !" },
        { EFileError::WRITE_ERROR, "Failed to write data in file !" },
        { EFileError::OUT_OF_BOUNDS, "Reading or Writing out of bounds !" },
        { EFileError::BUFFER_UNINITIALIZED, "Buffer hasn't been initialized !" },
    };


    static EFileError HandleError(EFileError error, int line, const char* file);
#define HANDLE_ERROR(error) HandleError(error, __LINE__, __FILE_NAME__)

    static EFileError SafeOpenFile(const char* path, const char* mode, std::FILE** pp_file)
    {
#ifdef _WIN32 // MinGW et MSVC
        return static_cast<EFileError>(fopen_s(pp_file, path, mode));
#else // Linux, WSL, macOS
        (*pp_file) = std::fopen(path, mode);
        return (*pp_file == nullptr ? EFileError::GENERAL_ERROR : EFileError::OK);
#endif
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

        virtual EFileError Open(const char* filepath, EFileMode mode);
        virtual EFileError Close();
        virtual bool EndOfFile(uint64_t position)                                        = 0;
        virtual EFileError Read(void* p_buffer, uint64_t byte_size, uint64_t start)      = 0;
        virtual EFileError Write(const void* buffer, uint64_t byte_size, uint64_t start) = 0;
        virtual EFileError Create(const char* filepath, uint64_t byte_size)              = 0;
        [[nodiscard]] virtual uint64_t GetFileByteSize() const;
    };

    class FileStream : public BaseFile
    {
    public:
        bool EndOfFile(uint64_t position) override;
        EFileError Read(void* p_buffer, uint64_t byte_size, uint64_t start) override;
        EFileError Write(const void* buffer, uint64_t byte_size, uint64_t start) override;
        EFileError Create(const char* filepath, uint64_t byte_size) override;
    };

    class FileBuffer : public BaseFile
    {
        uint8_t* mp_buffer    = nullptr;
        uint64_t m_bufferSize = 0;

        void ResizeBuffer(uint64_t size);
        void ClearBuffer();

    public:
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
