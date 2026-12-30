#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace fm
{
    // Un commentaire, en lecture seule
    class Comment
    {
        std::string m_keyword;
        std::string m_text;

    public:
        Comment(std::string keyword, std::string text);

        // Vide si le format n'a pas de mot-clé (JPEG)
        [[nodiscard]] const std::string& GetKeyword() const;

        // Toujours en UTF-8
        [[nodiscard]] const std::string& GetText() const;
    };

    // Tous les commentaires d'un fichier, en lecture seule et dans l'ordre du fichier
    class CommentData
    {
        std::vector<Comment> m_comments;

    public:
        CommentData() = default;

        // Prend possession des commentaires, sans copie
        explicit CommentData(std::vector<Comment>&& comments);

        [[nodiscard]] uint64_t GetCount() const;

        // nullptr si l'index est hors limites
        [[nodiscard]] const Comment* GetComment(uint64_t index) const;

        // Premier commentaire portant ce mot-clé, nullptr s'il n'y en a pas
        [[nodiscard]] const Comment* GetComment(std::string_view keyword) const;

        // Pour parcourir tous les commentaires, par exemple si un mot-clé est présent plusieurs fois
        [[nodiscard]] std::span<const Comment> GetComments() const;
    };
} // namespace fm
