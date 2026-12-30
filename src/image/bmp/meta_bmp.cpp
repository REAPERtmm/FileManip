#include <image/bmp/meta_bmp.h>

namespace fm
{
    void Meta_BMP::Read(BaseFile& file, const Header_BMP& header)
    {
        *this = {};
        if (header.InfoHeaderVersion() < 5)
            return;

        const EColorSpaceType_BMP color_space   = header.infoHeader->infoV4.colorSpaceType;
        uint64_t start                          = 14ull + header.infoHeader->infoV5.profileOffset;
        if (color_space == EColorSpaceType_BMP::PROFILE_EMBEDDED)
        {
            uint64_t end_of_profile = start + header.infoHeader->infoV5.profileSize;

            if (end_of_profile > file.GetFileByteSize())
                return;

            iccProfile.data.resize(header.infoHeader->infoV5.profileSize);
            file.Read(iccProfile.data.data(), header.infoHeader->infoV5.profileSize, start);
        }
        else if (color_space == EColorSpaceType_BMP::PROFILE_LINKED)
        {
            std::string path;
            while (file.EndOfFile(start) == false)
            {
                char c = '\0';
                if (file.Read(&c, 1, start++) != EFileError::OK)
                    return;
                if (c == '\0')
                {
                    iccProfile.linkedPath = path;
                    return;
                }
                path.push_back(c);
            }
        }
    }
} // namespace fm
