#include <file/file_stream.h>

namespace fm
{
    EFileError HandleError(EFileError error, int line, const char* file)
    {
        std::cerr << "Error has been thrown at line " << line << " in file " << file << " : \n[ERROR] " << ERROR_MSG.at(error) << std::endl;
        return error;
    }

    EFileError BaseFile::Seek(uint64_t position, int origin) const
    {
#ifdef _WIN32 // MinGW et MSVC
        return static_cast<EFileError>(_fseeki64(mp_file, position, origin));
#else
        return static_cast<EFileError>(fseeko(mp_file, position, origin));
#endif
    }

    BaseFile::BaseFile(const char* filepath, EFileMode mode)
    {
        EFileError error = BaseFile::Open(filepath, mode);
        if (error != EFileError::OK)
        {
            HANDLE_ERROR(error);
        }
    }

    EFileError BaseFile::Open(const char* filepath, EFileMode mode)
    {
        mp_filepath = filepath;
        m_mode      = mode;

        EFileError error = SafeOpenFile(mp_filepath, MODE.at(m_mode), &mp_file);
        if (error != EFileError::OK)
        {
            return HANDLE_ERROR(error);
        }
        return EFileError::OK;
    }

    EFileError BaseFile::Close()
    {
        EFileError error = static_cast<EFileError>(fclose(mp_file));
        if (error != EFileError::OK)
        {
            return HANDLE_ERROR(error);
        }
        return EFileError::OK;
    }

    uint64_t BaseFile::GetFileByteSize() const
    {
        EFileError error = Seek(0, SEEK_END);
#ifdef _WIN32 // MinGW et MSVC
        return _ftelli64(mp_file);
#else
        return = ftello(mp_file);
#endif
    }

    bool FileStream::EndOfFile(uint64_t position)
    {
        EFileError error = Seek(position);
        if (error != EFileError::OK)
            return true;
        return getc(mp_file) == EOF;
    }

    EFileError FileStream::Read(void* p_buffer, uint64_t byte_size, uint64_t start)
    {
        EFileError error = Seek(start);
        if (error != EFileError::OK)
        {
            return HANDLE_ERROR(error);
        }

        if (fread(p_buffer, 1, byte_size, mp_file) != byte_size)
        {
            return HANDLE_ERROR(EFileError::READ_ERROR);
        }
        return EFileError::OK;
    }

    EFileError FileStream::Write(const void* buffer, uint64_t byte_size, uint64_t start)
    {
        EFileError error = Seek(start);
        if (error != EFileError::OK)
        {
            return HANDLE_ERROR(error);
        }

        if (fwrite(buffer, 1, byte_size, mp_file) != byte_size)
        {
            return HANDLE_ERROR(EFileError::WRITE_ERROR);
        }
        return EFileError::OK;
    }

    EFileError FileStream::Create(const char* filepath, uint64_t byte_size)
    {
        BaseFile::Open(filepath, EFileMode::CLEAR_AND_WRITE);
        return EFileError::OK;
    }

    void FileBuffer::ResizeBuffer(uint64_t size)
    {
        uint8_t* buffer = new uint8_t[size];
        if (mp_buffer != nullptr)
        {
            memcpy(buffer, mp_buffer, std::min(size, m_bufferSize));
            ClearBuffer();
        }
        mp_buffer    = buffer;
        m_bufferSize = size;
    }

    void FileBuffer::ClearBuffer()
    {
        delete[] mp_buffer;
        mp_buffer    = nullptr;
        m_bufferSize = 0;
    }

    uint64_t FileBuffer::GetFileByteSize() const
    {
        if (m_bufferSize != 0)
        {
            return m_bufferSize;
        }
        return BaseFile::GetFileByteSize();
    }

    EFileError FileBuffer::Open(const char* filepath, EFileMode mode)
    {
        if (mp_file != nullptr)
        {
            Close();
        }

        EFileError error = BaseFile::Open(filepath, mode);
        if (error != EFileError::OK)
            return error;

        ResizeBuffer(GetFileByteSize());

        if (m_mode != EFileMode::CLEAR_AND_WRITE)
        {
            error = Seek(0);
            if (error == EFileError::OK && fread(mp_buffer, 1, m_bufferSize, mp_file) != m_bufferSize)
            {
                error = EFileError::READ_ERROR;
            }
        }

        if (error != EFileError::OK)
        {
            ClearBuffer();
            return HANDLE_ERROR(error);
        }
        return EFileError::OK;
    }

    EFileError FileBuffer::Close()
    {
        if (mp_file == nullptr)
        {
            return HANDLE_ERROR(EFileError::FILE_NOT_OPENED);
        }
        EFileError error = EFileError::OK;
        if (m_mode != EFileMode::READ)
        {
            error = Seek(0);
            if (error == EFileError::OK && fwrite(mp_buffer, 1, m_bufferSize, mp_file) != m_bufferSize)
            {
                error = EFileError::WRITE_ERROR;
            }
        }

        delete[] mp_buffer;
        mp_buffer    = nullptr;
        m_bufferSize = 0;

        error = BaseFile::Close();
        if (error != EFileError::OK)
        {
            return HANDLE_ERROR(error);
        }
        return EFileError::OK;
    }

    bool FileBuffer::EndOfFile(uint64_t position)
    {
        return position >= m_bufferSize;
    }

    EFileError FileBuffer::Read(void* p_buffer, uint64_t byte_size, uint64_t start)
    {
        if (mp_file == nullptr)
        {
            return HANDLE_ERROR(EFileError::FILE_NOT_OPENED);
        }
        if (mp_buffer == nullptr)
        {
            return HANDLE_ERROR(EFileError::BUFFER_UNINITIALIZED);
        }

        std::memcpy(p_buffer, mp_buffer + start, byte_size);
        if (start + byte_size > m_bufferSize)
        {
            return HANDLE_ERROR(EFileError::OUT_OF_BOUNDS);
        }

        return EFileError::OK;
    }

    EFileError FileBuffer::Write(const void* buffer, uint64_t byte_size, uint64_t start)
    {
        if (mp_file == nullptr)
        {
            return HANDLE_ERROR(EFileError::FILE_NOT_OPENED);
        }
        if (buffer == nullptr)
        {
            return HANDLE_ERROR(EFileError::INVALID_ARG);
        }

        if (mp_buffer == nullptr)
        {
            m_bufferSize = start + byte_size;
            mp_buffer    = new uint8_t[start + byte_size];
        }

        if (start + byte_size > m_bufferSize)
        {
            uint64_t new_buffer_size = start + byte_size;
            uint8_t* new_buffer      = new uint8_t[new_buffer_size];

            std::memcpy(new_buffer, mp_buffer, m_bufferSize);
            delete[] mp_buffer;
            mp_buffer    = new_buffer;
            m_bufferSize = new_buffer_size;
        }

        std::memcpy(mp_buffer + start, buffer, byte_size);

        return EFileError::OK;
    }

    EFileError FileBuffer::Create(const char* filepath, uint64_t byte_size)
    {
        BaseFile::Open(filepath, EFileMode::CLEAR_AND_WRITE);
        m_bufferSize = byte_size;
        mp_buffer    = new uint8_t[m_bufferSize];
        return EFileError::OK;
    }
} // namespace fm
