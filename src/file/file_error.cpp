#include <file/file_error.h>

#include <iostream>

namespace fm
{
    EFileError HandleError(EFileError error, int line, const char* file)
    {
        std::cerr << "Error has been thrown at line " << line << " in file " << file << " : \n[ERROR] " << ERROR_MSG.at(error) << std::endl;
        return error;
    }
} // namespace fm
