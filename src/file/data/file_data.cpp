#include <file/data/file_data.h>

namespace fm
{
    EFileError FileData::Init(BaseFile* file)
    {
        if (file == nullptr)
            return HANDLE_ERROR(EFileError::INVALID_ARG);

        mp_file = file;
        return Extract();
    }
} // namespace fm
