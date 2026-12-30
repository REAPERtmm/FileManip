#include <file/stream/base_file.h>

namespace fm
{
    static EFileError SafeOpenFile(const char* path, const char* mode, std::FILE** pp_file)
    {
#ifdef _WIN32 // MinGW et MSVC
        return static_cast<EFileError>(fopen_s(pp_file, path, mode));
#else // Linux, WSL, macOS
        (*pp_file) = std::fopen(path, mode);
        return (*pp_file == nullptr ? EFileError::GENERAL_ERROR : EFileError::OK);
#endif
    }

    EFileError BaseFile::Seek(uint64_t position, int origin) const
    {
        if (IsOpen() == false)
        {
            return HANDLE_ERROR(EFileError::FILE_NOT_OPENED);
        }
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

    BaseFile::~BaseFile()
    {
        if (IsOpen())
            BaseFile::Close();
    }

    EFileError BaseFile::Open(const char* filepath, EFileMode mode)
    {
        if (IsOpen())
        {
            Close();
        }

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
        if (IsOpen() == false)
            return HANDLE_ERROR(EFileError::FILE_NOT_OPENED);

        EFileError error = static_cast<EFileError>(fclose(mp_file));
        mp_file          = nullptr;
        if (error != EFileError::OK)
        {
            return HANDLE_ERROR(error);
        }
        return EFileError::OK;
    }

    uint64_t BaseFile::GetFileByteSize() const
    {
        EFileError error = Seek(0, SEEK_END);
        if (error != EFileError::OK)
        {
            error = HANDLE_ERROR(error);
            return 0;
        }
#ifdef _WIN32 // MinGW et MSVC
        return _ftelli64(mp_file);
#else
        return ftello(mp_file);
#endif
    }
} // namespace fm
