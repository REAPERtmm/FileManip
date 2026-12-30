#pragma once

#include <cerrno>
#include <cstdint>
#include <map>

namespace fm
{
    // Les codes propres à la lib commencent à 1000 pour ne jamais chevaucher ceux de errno.
    enum class EFileError : int32_t
    {
        UNKNOWN_ERROR = -1,
        OK            = 0,
        GENERAL_ERROR = 1,
        INVALID_ARG   = EINVAL,
        INVALID_PATH  = ENOENT,
        ACCESS_DENIED = EACCES,
        FILE_EXIST    = EEXIST,
        NO_MEMORY     = ENOMEM,
        INVALID_DESC  = EBADF,

        FILE_NOT_OPENED = 1000,
        READ_ERROR,
        WRITE_ERROR,
        OUT_OF_BOUNDS,
        BUFFER_UNINITIALIZED,
        INVALID_FORMAT,
        NOT_SUPPORTED,
    };

    inline const std::map<EFileError, const char*> ERROR_MSG = {
        { EFileError::UNKNOWN_ERROR, "Unknown error code ?.." },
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
        { EFileError::INVALID_FORMAT, "The file content doesn't match the expected format !" },
        { EFileError::NOT_SUPPORTED, "This feature isn't supported yet !" },
    };

    EFileError HandleError(EFileError error, int line, const char* file);

#ifdef NDEBUG
#define HANDLE_ERROR(error) ((void)0, (error))
#else
#define HANDLE_ERROR(error) HandleError(error, __LINE__, __FILE_NAME__)
#endif

} // namespace fm
