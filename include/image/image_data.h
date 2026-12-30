#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include <helper/color_helper.h>

namespace fm
{
    // Image brute en lecture seule, indépendante du format d'origine :
    //   - pixels ligne par ligne, la première ligne est en haut ;
    //   - composantes entre 0 et 1, telles qu'encodées dans le fichier (aucune correction gamma) ;
    //   - alpha non prémultiplié, à 1 si le format n'en fournit pas.
    class ImageData
    {
        uint32_t m_width  = 0;
        uint32_t m_height = 0;
        std::vector<ColorRGBA32f> m_pixels; // vide ou width * height

    public:
        ImageData() = default;

        // Dimensions connues mais pixels non décodés
        ImageData(uint32_t width, uint32_t height);

        // Prend possession des pixels, sans copie. Ils sont ignorés si leur nombre ne correspond pas aux dimensions.
        ImageData(uint32_t width, uint32_t height, std::vector<ColorRGBA32f>&& pixels);

        [[nodiscard]] uint32_t GetWidth() const;

        [[nodiscard]] uint32_t GetHeight() const;

        [[nodiscard]] bool HasPixels() const;

        // nullptr hors de l'image ou si les pixels ne sont pas décodés
        [[nodiscard]] const ColorRGBA32f* GetPixel(uint32_t x, uint32_t y) const;

        [[nodiscard]] std::span<const ColorRGBA32f> GetPixels() const;
    };
} // namespace fm
