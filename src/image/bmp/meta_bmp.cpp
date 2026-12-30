#include <image/bmp/meta_bmp.h>

namespace fm
{
    void Meta_BMP::Read(BaseFile& file, uint64_t start, const Header_BMP& header)
    {
        *this = {};
        if (header.IsInfoHeader() < 4)
            return;

        // TODO: utiliser infoV5.profileOffset, le profil n'est pas forcément juste après la palette
        const EColorSpaceType_BMP color_space = header.infoHeader->infoV4.colorSpaceType;
        if (color_space == EColorSpaceType_BMP::PROFILE_EMBEDDED)
        {
            const uint64_t profile_size = header.infoHeader->infoV5.profileSize;
            if (start + profile_size > file.GetFileByteSize())
                return;
            iccProfile.data.resize(profile_size);
            file.Read(iccProfile.data.data(), profile_size, start);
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
