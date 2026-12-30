#include <file/stream/file_buffer.h>

#include <algorithm>
#include <cstring>

namespace fm
{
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
    FileBuffer::~FileBuffer()
    {
        if (IsOpen())
        {
            FileBuffer::Close();
        }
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
        if (IsOpen())
        {
            Close();
        }

        EFileError error = BaseFile::Open(filepath, mode);
        if (error != EFileError::OK)
            return HANDLE_ERROR(error);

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
            Close();
            return HANDLE_ERROR(error);
        }
        return EFileError::OK;
    }

    EFileError FileBuffer::Close()
    {
        if (IsOpen() == false)
        {
            return HANDLE_ERROR(EFileError::FILE_NOT_OPENED);
        }

        EFileError error = EFileError::OK;
        if (mp_buffer != nullptr && m_mode != EFileMode::READ)
        {
            error = Seek(0);
            if (error == EFileError::OK && fwrite(mp_buffer, 1, m_bufferSize, mp_file) != m_bufferSize)
            {
                error = EFileError::WRITE_ERROR;
            }
        }

        ClearBuffer();

        auto close_error = BaseFile::Close();
        error            = error == EFileError::OK ? close_error : error;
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

        if (start > m_bufferSize || byte_size > m_bufferSize - start)
        {
            return HANDLE_ERROR(EFileError::OUT_OF_BOUNDS);
        }
        std::memcpy(p_buffer, mp_buffer + start, byte_size);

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
            mp_buffer    = new uint8_t[start + byte_size]();
        }

        if (start + byte_size > m_bufferSize)
        {
            uint64_t new_buffer_size = start + byte_size;
            uint8_t* new_buffer      = new uint8_t[new_buffer_size]();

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
        auto error = BaseFile::Open(filepath, EFileMode::CLEAR_AND_WRITE);
        if (error != EFileError::OK)
        {
            return HANDLE_ERROR(error);
        }
        m_bufferSize = byte_size;
        mp_buffer    = new uint8_t[m_bufferSize]();
        return EFileError::OK;
    }
} // namespace fm
