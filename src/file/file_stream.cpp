#include <file/file_stream.h>

namespace fm
{
    EFileError HandleError(EFileError error, int line, const char* file)
    {
        std::cerr << "Error has been thrown at line " << line << " in file " << file << " : \n[ERROR] " << ERROR_MSG.at(error) << std::endl;
        return error;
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

    bool FileStream::EndOfFile(uint64_t position)
    {
        EFileError error = static_cast<EFileError>(fseek(mp_file, position, SEEK_SET));
        if (error != EFileError::OK)
            return true;
        return feof(mp_file);
    }

    EFileError FileStream::Read(void* p_buffer, uint64_t byte_size, uint64_t start)
    {
        EFileError error = static_cast<EFileError>(fseek(mp_file, start, SEEK_SET));
        if (error != EFileError::OK)
        {
            return HANDLE_ERROR(error);
        }

        if (fread(p_buffer, byte_size, 1, mp_file) != 1)
        {
            return HANDLE_ERROR(EFileError::READ_ERROR);
        }
        return EFileError::OK;
    }

    EFileError FileStream::Write(const void* buffer, uint64_t byte_size, uint64_t start)
    {
        EFileError error = static_cast<EFileError>(fseek(mp_file, start, SEEK_SET));
        if (error != EFileError::OK)
        {
            return HANDLE_ERROR(error);
        }

        if (fwrite(buffer, byte_size, 1, mp_file) != 1)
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

    uint64_t FileBuffer::GetFileByteSize() const
    {
        if (m_bufferSize != 0)
        {
            return m_bufferSize;
        }
        uint64_t size = 0;
        while (fgetc(mp_file) != EOF)
        {
            ++size;
        }
        return size;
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

        m_bufferSize = GetFileByteSize();
        mp_buffer    = new uint8_t[m_bufferSize];

        if (m_mode != EFileMode::CLEAR_AND_WRITE)
        {
            error = static_cast<EFileError>(fseek(mp_file, 0, SEEK_SET));
            if (error != EFileError::OK)
            {
                return HANDLE_ERROR(error);
            }
            if (fread(mp_buffer, m_bufferSize, 1, mp_file) != 1)
            {
                return HANDLE_ERROR(EFileError::READ_ERROR);
            }
        }

        return EFileError::OK;
    }

    EFileError FileBuffer::Close()
    {
        if (mp_file == nullptr)
        {
            return HANDLE_ERROR(EFileError::FILE_NOT_OPENED);
        }
        if (m_mode != EFileMode::READ)
        {
            EFileError error = static_cast<EFileError>(fseek(mp_file, 0, SEEK_SET));
            if (error != EFileError::OK)
            {
                return HANDLE_ERROR(error);
            }
            if (fwrite(mp_buffer, m_bufferSize, 1, mp_file) != 1)
            {
                return HANDLE_ERROR(EFileError::WRITE_ERROR);
            }
        }
        return BaseFile::Close();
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
