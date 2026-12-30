#include <file/data/comment_data.h>

#include <utility>

namespace fm
{
    Comment::Comment(std::string keyword, std::string text) : m_keyword(std::move(keyword)), m_text(std::move(text))
    {
    }

    const std::string& Comment::GetKeyword() const
    {
        return m_keyword;
    }

    const std::string& Comment::GetText() const
    {
        return m_text;
    }

    CommentData::CommentData(std::vector<Comment>&& comments) : m_comments(std::move(comments))
    {
    }

    uint64_t CommentData::GetCount() const
    {
        return m_comments.size();
    }

    const Comment* CommentData::GetComment(uint64_t index) const
    {
        if (index >= m_comments.size())
            return nullptr;
        return &m_comments[index];
    }

    const Comment* CommentData::GetComment(std::string_view keyword) const
    {
        for (const Comment& comment : m_comments)
        {
            if (comment.GetKeyword() == keyword)
                return &comment;
        }
        return nullptr;
    }

    std::span<const Comment> CommentData::GetComments() const
    {
        return m_comments;
    }
} // namespace fm
