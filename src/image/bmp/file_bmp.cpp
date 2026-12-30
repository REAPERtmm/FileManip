#include <image/bmp/file_bmp.h>

#include <image/bmp/decoder_bmp.h>
#include <image/bmp/palette_bmp.h>

namespace fm
{
    EFileError FileData_BMP::Extract()
    {
        m_meta  = {};
        m_image = {};

        uint64_t seeker  = 0;
        EFileError error = m_header.Read(*mp_file, seeker);
        if (error != EFileError::OK)
            return error;

        Palette_BMP palette;
        error = palette.Read(*mp_file, seeker, m_header);
        if (error != EFileError::OK)
            return error;

        m_meta.Read(*mp_file, seeker, m_header);

        return Decoder_BMP(*mp_file, m_header, palette).Decode(m_image);
    }
} // namespace fm
