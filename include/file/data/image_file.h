#pragma once

#include <image/image_data.h>

namespace fm
{
    // Contrat des fichiers qui contiennent une image.
    class IImageFile
    {
    public:
        virtual ~IImageFile() = default;

        // Jamais nullptr. L'image appartient au FileData : le pointeur est valable tant que celui-ci existe,
        // et son contenu est remplacé par un nouvel Init().
        [[nodiscard]] virtual const ImageData* GetImage() const = 0;
    };
} // namespace fm
