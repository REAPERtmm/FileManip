#pragma once

#include <file/data/comment_file.h>
#include <file/data/file_data.h>
#include <file/data/image_file.h>
#include <image/png/header_png.h>
#include <image/png/meta_png.h>

namespace fm
{
    class FileData_PNG : public FileData, public IImageFile, public ICommentFile
    {
        Header_PNG m_header;
        Meta_PNG m_meta;
        ImageData m_image;
        CommentData m_comments;

        EFileError Extract() override;

    public:
        [[nodiscard]] const ImageData* GetImage() const override { return &m_image; }

        [[nodiscard]] const CommentData* GetComments() const override { return &m_comments; }
    };
} // namespace fm
