#include <file/stream/file_stream.h>

namespace fm
{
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
        auto error = BaseFile::Open(filepath, EFileMode::CLEAR_AND_WRITE);
        if (error != EFileError::OK)
        {
            return HANDLE_ERROR(error);
        }
        return EFileError::OK;
    }
} // namespace fm
