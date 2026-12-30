#include <image/image_data.h>

#include <utility>

namespace fm
{
    ImageData::ImageData(uint32_t width, uint32_t height) : m_width(width), m_height(height)
    {
    }

    ImageData::ImageData(uint32_t width, uint32_t height, std::vector<ColorRGBA32f>&& pixels) : m_width(width), m_height(height)
    {
        if (pixels.size() == static_cast<uint64_t>(width) * height)
            m_pixels = std::move(pixels);
    }

    uint32_t ImageData::GetWidth() const
    {
        return m_width;
    }

    uint32_t ImageData::GetHeight() const
    {
        return m_height;
    }

    bool ImageData::HasPixels() const
    {
        return m_pixels.empty() == false;
    }

    const ColorRGBA32f* ImageData::GetPixel(uint32_t x, uint32_t y) const
    {
        if (HasPixels() == false || x >= m_width || y >= m_height)
            return nullptr;
        return &m_pixels[static_cast<uint64_t>(y) * m_width + x];
    }

    std::span<const ColorRGBA32f> ImageData::GetPixels() const
    {
        return m_pixels;
    }
} // namespace fm
