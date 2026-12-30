#pragma once

#include <file/data/comment_file.h>
#include <file/data/file_data.h>
#include <file/data/image_file.h>
#include <image/jpeg/header_jpeg.h>
#include <image/jpeg/meta_jpeg.h>

namespace fm
{
    class FileData_JPEG : public FileData, public IImageFile, public ICommentFile
    {
        Header_JPEG m_header;
        Meta_JPEG m_meta;
        ImageData m_image;
        CommentData m_comments;

        EFileError Extract() override;

    public:
        [[nodiscard]] const ImageData* GetImage() const override { return &m_image; }

        [[nodiscard]] const CommentData* GetComments() const override { return &m_comments; }
    };
} // namespace fm
