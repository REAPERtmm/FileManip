#pragma once

#include <file/data/file_data.h>
#include <file/data/image_file.h>
#include <image/bmp/header_bmp.h>
#include <image/bmp/meta_bmp.h>

namespace fm
{
    class FileData_BMP : public FileData, public IImageFile
    {
        Header_BMP m_header;
        Meta_BMP m_meta;
        ImageData m_image;

        EFileError Extract() override;

    public:
        [[nodiscard]] const ImageData* GetImage() const override { return &m_image; }
    };
} // namespace fm
