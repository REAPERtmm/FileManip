#pragma once

#include <file/data/comment_data.h>

namespace fm
{
    // Contrat des fichiers qui peuvent contenir des commentaires.
    class ICommentFile
    {
    public:
        virtual ~ICommentFile() = default;

        // Jamais nullptr. Les commentaires appartiennent au FileData : le pointeur est valable tant que celui-ci existe,
        // et son contenu est remplacé par un nouvel Init().
        [[nodiscard]] virtual const CommentData* GetComments() const = 0;
    };
} // namespace fm
