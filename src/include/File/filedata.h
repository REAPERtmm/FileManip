#pragma once
#include "filestream.h"


namespace fm {

    enum class FileDataType : uint32_t {
        UNKNOWN             = 0,
        TEXT                = 1,
        IMAGE               = 2,
        SON                 = 4,
        MULTIPLE_IMAGES     = 8,
        DOCUMENT            = 16,
        VIDEO               = MULTIPLE_IMAGES | SON,
        ALL                 = UINT32_MAX
    };

    template<typename Header>
    class FileData {
    protected:
        BaseFile* _pFile;
        Header _header;

        FileData();

        virtual bool extract() = 0;
    public:
        virtual ~FileData() = default;

        virtual bool init(BaseFile* pFile);

        virtual uint32_t get_type() { return static_cast<uint32_t>(FileDataType::UNKNOWN); }
    };

    template<typename Header>
    FileData<Header>::FileData() {
        _pFile = nullptr;
    }

    template<typename Header>
    bool FileData<Header>::init(BaseFile *pFile) {
        _pFile = pFile;
        if (extract() == false) return true;
        return false;
    }
}
