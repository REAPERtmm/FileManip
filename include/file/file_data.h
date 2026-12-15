#pragma once
#include <file/file_stream.h>


namespace fm
{

    enum class EFileDataType : uint32_t
    {
        UNKNOWN         = 0,
        TEXT            = 1,
        IMAGE           = 2,
        SON             = 4,
        MULTIPLE_IMAGES = 8,
        DOCUMENT        = 16,
        VIDEO           = MULTIPLE_IMAGES | SON,
        ALL             = UINT32_MAX
    };

    template <typename Header>
    class FileData
    {
    protected:
        BaseFile* mp_file;
        Header m_header;

        FileData();

        virtual bool Extract() = 0;

    public:
        virtual ~FileData() = default;

        virtual bool Init(BaseFile* p_file);

        virtual uint32_t GetType() { return static_cast<uint32_t>(EFileDataType::UNKNOWN); }
    };

    template <typename Header>
    FileData<Header>::FileData()
    {
        mp_file = nullptr;
    }

    template <typename Header>
    bool FileData<Header>::Init(BaseFile* p_file)
    {
        mp_file = p_file;
        if (Extract() == false)
            return true;
        return false;
    }
} // namespace fm
