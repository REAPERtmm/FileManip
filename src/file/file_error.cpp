#include <file/file_error.h>

#include <iostream>

namespace fm
{
    EFileError HandleError(EFileError error, int line, const char* file)
    {
        if (error == EFileError::OK)
            return error;

        auto value          = ERROR_MSG.find(error);
        const char* message = "Unsupported error code...";
        if (value != ERROR_MSG.end())
        {
            message = value->second;
        }
        std::cerr << "Error at line " << line << " in " << file << " : [ERROR] " << message << std::endl;
        return error;
    }
} // namespace fm
