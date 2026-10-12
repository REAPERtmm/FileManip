#pragma once

#include <cstdint>
#include <iostream>
#include <map>
#include <cstring>




namespace fm {

    enum class FileError : uint32_t {
        OK,
        GENERAL_ERROR,
        INVALID_ARG = EINVAL,
        INVALID_PATH = ENOENT,
        ACCESS_DENIED = EACCES,
        FILE_EXIST = EEXIST,
        NO_MEMORY = ENOMEM,
        INVALID_DESC = EBADF,
        FILE_NOT_OPENED,
        READ_ERROR,
        WRITE_ERROR,
        OUT_OF_BOUNDS,
        BUFFER_UNINITIALIZED,
    };

    enum class FileMode : uint32_t {
        READ,
        WRITE,
        READ_AND_WRITE,
        CLEAR_AND_WRITE,
    };

    static const std::map<FileMode, const char*> MODE = {
        {FileMode::READ, "rb"},
        {FileMode::WRITE, "ab"},
        {FileMode::READ_AND_WRITE, "rb+"},
        {FileMode::CLEAR_AND_WRITE, "wb+"},
    };

    static const std::map<FileError, const char*> ERROR_MSG = {
        { FileError::OK, "OK" },
        { FileError::GENERAL_ERROR, "Unknown source of error..." },
        { FileError::INVALID_ARG, "Arguments passed in function were invalid !" },
        { FileError::INVALID_PATH, "Path used in arguments doesn't exist !" },
        { FileError::ACCESS_DENIED, "Access has been denied !" },
        { FileError::FILE_EXIST, "The file already exist !" },
        { FileError::NO_MEMORY, "There were not enough memory ! (it's cooked bro delete the project)" },
        { FileError::INVALID_DESC, "The descriptor were invalid !" },
        { FileError::FILE_NOT_OPENED, "The file hasn't been opened yet !" },
        { FileError::READ_ERROR, "Failed to read data in file !" },
        { FileError::WRITE_ERROR, "Failed to write data in file !" },
        { FileError::OUT_OF_BOUNDS, "Reading or Writing out of bounds !" },
        { FileError::BUFFER_UNINITIALIZED, "Buffer hasn't been initialized !" },
    };


    static FileError HandleError(FileError error, int line, const char* file);
#define HANDLE_ERROR(error) HandleError(error, __LINE__, __FILE_NAME__)

    static FileError SafeOpenFile(const char* path, const char* mode, std::FILE** ppFile) {
#ifdef _WIN32                           // MinGW et MSVC
        return static_cast<FileError>(fopen_s(ppFile, path, mode));
#else                                     // Linux, WSL, macOS
        (*ppFile) = std::fopen(path, mode);
        return (*ppFile == nullptr ? FileError::GENERAL_ERROR : FileError::OK);
#endif
    };

    class BaseFile {
    protected:
        const char* _filepath = "";
        FileMode _mode = FileMode::READ;
        std::FILE* _pFile = nullptr;

    public:
        BaseFile() = default;
        BaseFile(const char* filepath, FileMode mode);

        virtual ~BaseFile() = default;

        virtual FileError open(const char* filepath, FileMode mode);
        virtual FileError close();
        virtual bool end_of_file(uint64_t position) = 0;
        virtual FileError read(void* pBuffer, uint64_t byte_size, uint64_t start) = 0;
        virtual FileError write(const void* buffer, uint64_t byte_size, uint64_t start) = 0;
        virtual FileError create(const char* filepath, uint64_t byte_size) = 0;
    };

    class FileStream : public BaseFile {
    public:
        bool end_of_file(uint64_t position) override;
        FileError read(void* pBuffer, uint64_t byte_size, uint64_t start) override;
        FileError write(const void *buffer, uint64_t byte_size, uint64_t start) override;
        FileError create(const char *filepath, uint64_t byte_size) override;
    };

    class FileBuffer : public BaseFile {
        uint8_t* _buffer = nullptr;
        uint64_t _bufferSize = 0;
    public:
        [[nodiscard]] uint8_t* data() const { return _buffer; }
        [[nodiscard]] uint64_t get_file_byte_size() const;

        FileError open(const char *filepath, FileMode mode) override;
        FileError close() override;
        bool end_of_file(uint64_t position) override;
        FileError read(void* pBuffer, uint64_t byte_size, uint64_t start) override;
        FileError write(const void *buffer, uint64_t byte_size, uint64_t start) override;
        FileError create(const char* filepath, uint64_t byte_size) override;
    };

} // fm