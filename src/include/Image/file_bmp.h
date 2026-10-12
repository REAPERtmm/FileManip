#pragma once

#include "../File/filedata.h"
#include "../Tool/color_helper.h"
#include <bitset>
#include <cmath>
#include "Tool/bit_helper.h"

namespace fm {

#pragma pack(push, 1)

    struct FileCOREHeaderBMP {
        int16_t width{0};
        int16_t height{0};
        uint16_t planes{0};
        uint16_t bits_per_pixel{0};
    };

    struct FileINFOv1HeaderBMP {
        int32_t width{0};
        int32_t height{0};
        uint16_t planes{0};
        uint16_t bits_per_pixel{0};
        uint32_t compression{0};
        uint32_t image_size{0};
        uint32_t pixel_per_meter_x{0};
        uint32_t pixel_per_meter_y{0};
        uint32_t num_color_in_palette{0};
        uint32_t num_important_color{0};
    };

    struct FileINFOv2HeaderBMP {
        uint32_t red_mask{0};
        uint32_t green_mask{0};
        uint32_t blue_mask{0};
    };

    struct FileINFOv3HeaderBMP {
        uint32_t alpha_mask{0};
    };

    enum class FileBMP_ColorSpaceType : uint32_t {
        LCS_CALIBRATED_RGB          = 0x00000000,
        LCS_sRGB                    = 0x73524742,
        LCS_WINDOWS_COLOR_SPACE     = 0x57696E20,
        PROFILE_LINKED              = 0x4C494E4B,
        PROFILE_EMBEDDED            = 0x4D424544
    };

    enum class FileBMP_Intent : uint32_t {
        UNKNOWN_INTENT          = 0,
        LCS_GM_BUSINESS         = 1,
        LCS_GM_GRAPHICS         = 2,
        LCS_GM_IMAGES           = 4,
        LCS_GM_ABS_COLORIMETRIC = 8
    };

    struct FileINFOv4HeaderBMP {
        FileBMP_ColorSpaceType color_space_type = FileBMP_ColorSpaceType::LCS_CALIBRATED_RGB;
        uint32_t endpoints[3][3]{ { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
        uint32_t gamma_red{0};
        uint32_t gamma_green{0};
        uint32_t gamma_blue{0};
    };

    struct FileINFOv5HeaderBMP {
        FileBMP_Intent intent = FileBMP_Intent::UNKNOWN_INTENT;
        uint32_t profile_offset{0};
        uint32_t profile_size{0};
        uint32_t reserved{0};
    };

    struct FileINFOHeaderBMP {
        static constexpr uint32_t OFFSET_BY_VERSION[5] = { 40, 52, 56, 108, 124 };
        FileINFOv1HeaderBMP info_v1{};
        FileINFOv2HeaderBMP info_v2{};
        FileINFOv3HeaderBMP info_v3{};
        FileINFOv4HeaderBMP info_v4{};
        FileINFOv5HeaderBMP info_v5{};
        uint8_t version{0};
    };


    struct FileColorMapBMP {
        uint8_t* color_map{nullptr};
        uint8_t byte_per_color{0};
        uint32_t num_color{0};
    };

    struct  FileICCProfileBMP {
        union {
            uint8_t* profile_data{nullptr};
            char* linked_path;
        };
        uint32_t profile_data_size{0};
    };

    enum class FileBMP_Signature : uint16_t {
        BM = 0x424D,
        BA = 0x4241,
        CI = 0x4349,
        CP = 0x4350,
        IC = 0x4943,
        PT = 0x5054
    };

    struct FileHeaderBMP {
        FileBMP_Signature signature;
        uint32_t file_size;
        uint16_t app_signature1;
        uint16_t app_signature2;
        uint32_t data_offset;
        uint32_t header_size;

        // DIB
        FileCOREHeaderBMP* core_header;
        FileINFOHeaderBMP* info_header;

        bool use_mask = false;
        uint32_t mask[4] = { 0, 0, 0, 0 };

        // color map
        FileColorMapBMP color_map;

        // ICC Profile
        FileICCProfileBMP icc_profile;

        [[nodiscard]] uint32_t get_width() const;
        [[nodiscard]] uint32_t get_height() const;
        [[nodiscard]] uint16_t get_planes() const;
        [[nodiscard]] uint16_t get_bits_per_pixel() const;
        [[nodiscard]] bool is_core_header() const;
        [[nodiscard]] uint8_t is_info_header() const;
    };

#pragma pack(pop)

    class FileDataBMP : public FileData<FileHeaderBMP> {
        uint32_t bytes_per_row{0};
        uint32_t used_bytes_per_row{0};
        uint32_t data_size{0};
        uint8_t* p_raw_data{nullptr};
        BGRA8u* pixels{nullptr};

        uint64_t extract_core_header(uint64_t start);
        uint64_t extract_info_header(uint64_t start);
        uint64_t extract_mask(uint64_t start);
        uint64_t extract_color_map(uint64_t start);
        uint64_t extract_profile_icc(uint64_t start);

        void extract_pixels(uint64_t start);
        void extract_pixels_rle4(uint64_t start);
        void extract_pixels_rle8(uint64_t start);

        void extract_raw_data(uint64_t start);
        void convert_raw_to_pixels_color_map() const;
        void convert_raw_to_pixels_mask() const;
        void convert_raw_to_pixels() const;

        [[nodiscard]] bool use_rle4() const;
        [[nodiscard]] bool use_rle8() const;

        static uint8_t apply_mask_to_pixel(uint32_t pixel, uint32_t mask) ;
    public:
        FileDataBMP() = default;
        ~FileDataBMP() override = default;

        bool extract() override;
        uint32_t get_type() override;
    };

} // fm