#pragma once
#include <functional>
#include <vector>

#include "../File/filedata.h"
#include "file_bmp.h"
#include "Tool/checksum_helper.h"
#include <cstring>

namespace fm {

    constexpr uint8_t PNG_SIGNATURE = 0x89;
    constexpr uint32_t PNG = 0x00474E50;

#pragma pack(push, 1)

    struct FileHeaderPNG {
        uint8_t signature;
        uint8_t png[3];
        uint8_t CR_LF[2];
        uint8_t eof_dos;
        uint8_t LF;
    };

    enum class PNG_CHUNK_TYPE : uint32_t {
        IHDR = 0x52444849,
        PLTE = 0x45544C50,
        IDAT = 0x54414449,
        IEND = 0x444E4549,

        tRNS = 0x534E5274,
        gAMA = 0x414D4167,
        cHRM = 0x4D524863,
        sRGB = 0x42475273,
        iCCP = 0x50434369,
        tEXt = 0x74584574,
        zTXt = 0x7458547A,
        iTXt = 0x74585469,
        bKGD = 0x44474B62,
        pHYs = 0x73594870,
        sBIT = 0x54494273,
        sPLT = 0x544C5073,
        hIST = 0x54534968,
        tIME = 0x454D4974,
    };

    enum class PNG_COLOR_TYPE : uint8_t {
        GRAYSCALE = 0,
        TRUE_COLOR = 2,
        INDEXED = 3,
        GRAYSCALE_ALPHA = 4,
        TRUE_COLOR_ALPHA = 6,
    };

    enum class PNG_RENDERING_INTENT : uint8_t {
        PERCEPTUAL = 0,
        RELATIVE_COLORIMETRIC = 1,
        SATURATION = 2,
        ABSOLUTE_COLORIMETRIC = 3,
    };

    enum class PNG_PHYSICAL_UNIT : uint8_t {
        UNKNOWN     = 0,
        METER       = 1
    };

    struct FileChunkHeaderPNG {
        uint32_t data_size;
        union {
            uint8_t chunk_type[4];
            PNG_CHUNK_TYPE chunk_type_enum;
        };
        uint32_t CRC;
    };

    struct FileChunkPNG_IHDR {
        int32_t width;
        int32_t height;
        uint8_t bit_depth;
        PNG_COLOR_TYPE color_type;
        uint8_t compression;
        uint8_t filter_method;
        uint8_t interlace;
    };

    struct FileChunkPNG_PLTE {
        std::vector<RGB8u> palette;
    };

    struct FileChunkPNG_tRNS {
        PNG_COLOR_TYPE color_type;
        union {
            uint16_t gray_value;
            RGB16u rgb_value{};
            std::vector<uint8_t> palette_indices;
        };

        ~FileChunkPNG_tRNS() {
            if (color_type == PNG_COLOR_TYPE::INDEXED) {
                palette_indices.~vector<uint8_t>();
            }
        }
    };

    struct FileChunkPNG_gAMA {
        uint32_t gamma;
    };

    struct FileChunkPNG_cHRM {
        uint32_t white_point_x;
        uint32_t white_point_y;
        uint32_t red_point_x;
        uint32_t red_point_y;
        uint32_t green_point_x;
        uint32_t green_point_y;
        uint32_t blue_point_x;
        uint32_t blue_point_y;
    };

    struct FileChunkPNG_sRGB {
        PNG_RENDERING_INTENT intent;
    };

    struct FileChunkPNG_iCCP {
        std::string profile_name;
        uint8_t compression_method;
        std::vector<uint8_t> compressed_profile;
    };

    struct FileChunkPNG_tEXt {
        std::string keyword;
        std::string text;
    };

    struct FileChunkPNG_zTXt {
        std::string keyword;
        uint8_t compression_method;
        std::vector<uint8_t> compressed_text;
    };

    struct FileChunkPNG_iTXt {
        std::string keyword;
        uint8_t compression_flag;
        uint8_t compression_method;
        std::string language_tag;
        std::string translated_keyword;
        std::vector<uint8_t> text;
    };

    struct FileChunkPNG_bKGD {
        PNG_COLOR_TYPE color_type;

        union {
            uint16_t gray_value = 0;
            RGB16u rgb_value;
            uint8_t palette_index;
        };
    };

    struct FileChunkPNG_pHYs {
        uint32_t pixel_per_unit_x;
        uint32_t pixel_per_unit_y;
        PNG_PHYSICAL_UNIT unit;
    };

    struct FileChunkPNG_sBIT {
        PNG_COLOR_TYPE color_type;
        union {
            uint8_t gray_value = 0;
            RGB8u rgb_value;
            struct {
                uint8_t gray;
                uint8_t alpha;
            } gray_alpha_value;
            RGBA8u rgba_value;
        };
    };

    struct PNG_sPLT_Entry8 {
        RGBA8u color;
        uint16_t frequency;
    };

    struct PNG_sPLT_Entry16 {
        RGBA16u color;
        uint16_t frequency;
    };

    struct FileChunkPNG_sPLT {
        std::string name;
        uint8_t sample_depth;
        uint8_t* entries;
        uint32_t entry_count;

        [[nodiscard]] PNG_sPLT_Entry8* get_entries_8() const { return BitHelper::PointerCast<PNG_sPLT_Entry8>(entries); }
        [[nodiscard]] PNG_sPLT_Entry16* get_entries_16() const { return BitHelper::PointerCast<PNG_sPLT_Entry16>(entries); }
    };

    struct FileChunkPNG_hIST {
        FileChunkPNG_PLTE* plte;
        std::vector<uint16_t> frequencies;
    };

    struct FileChunkPNG_tIME {
        uint16_t year;
        uint8_t  month;
        uint8_t  day;
        uint8_t  hour;
        uint8_t  minute;
        uint8_t  second;
    };

#pragma pack(pop)

    class FileDataPNG : public FileData<FileHeaderPNG> {
        FileChunkPNG_IHDR _IHDR;

        FileChunkPNG_PLTE* _PLTE = nullptr;
        FileChunkPNG_tRNS* _tRNS = nullptr;
        FileChunkPNG_gAMA* _gAMA = nullptr;
        FileChunkPNG_cHRM* _cHRM = nullptr;
        FileChunkPNG_sRGB* _sRGB = nullptr;
        FileChunkPNG_iCCP* _iCCP = nullptr;
        FileChunkPNG_bKGD* _bKGD = nullptr;
        FileChunkPNG_pHYs* _pHYs = nullptr;
        FileChunkPNG_sBIT* _sBIT = nullptr;
        FileChunkPNG_hIST* _hIST = nullptr;
        FileChunkPNG_tIME* _tIME = nullptr;

        std::vector<FileChunkPNG_tEXt> _tEXt;
        std::vector<FileChunkPNG_zTXt> _zTXt;
        std::vector<FileChunkPNG_iTXt> _iTXt;
        std::vector<FileChunkPNG_sPLT> _sPLT;

        // std::vector<FileChunkHeaderPNG> _IDAT;
        std::vector<FileChunkHeaderPNG> chunks_header;

        bool extract() override;
        bool check_header_valid();

        static void extract_chunk_IHDR(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_PLTE(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_IDAT(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_IEND(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_tRNS(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_gAMA(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_cHRM(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_sRGB(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_iCCP(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_tEXt(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_zTXt(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_iTXt(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_bKGD(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_pHYs(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_sBIT(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_sPLT(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_hIST(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);
        static void extract_chunk_tIME(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);

        using ChunkExtractFunc = void(*)(FileDataPNG& png_data, const uint8_t* data, uint32_t data_size);

        const std::map<PNG_CHUNK_TYPE, ChunkExtractFunc> chunk_extract_func_table = {
            { PNG_CHUNK_TYPE::IHDR, extract_chunk_IHDR },
            { PNG_CHUNK_TYPE::PLTE, extract_chunk_PLTE },
            { PNG_CHUNK_TYPE::IDAT, extract_chunk_IDAT },
            { PNG_CHUNK_TYPE::IEND, extract_chunk_IEND },
            { PNG_CHUNK_TYPE::tRNS, extract_chunk_tRNS },
            { PNG_CHUNK_TYPE::gAMA, extract_chunk_gAMA },
            { PNG_CHUNK_TYPE::cHRM, extract_chunk_cHRM },
            { PNG_CHUNK_TYPE::sRGB, extract_chunk_sRGB },
            { PNG_CHUNK_TYPE::iCCP, extract_chunk_iCCP },
            { PNG_CHUNK_TYPE::tEXt, extract_chunk_tEXt },
            { PNG_CHUNK_TYPE::zTXt, extract_chunk_zTXt },
            { PNG_CHUNK_TYPE::iTXt, extract_chunk_iTXt },
            { PNG_CHUNK_TYPE::bKGD, extract_chunk_bKGD },
            { PNG_CHUNK_TYPE::pHYs, extract_chunk_pHYs },
            { PNG_CHUNK_TYPE::sBIT, extract_chunk_sBIT },
            { PNG_CHUNK_TYPE::sPLT, extract_chunk_sPLT },
            { PNG_CHUNK_TYPE::hIST, extract_chunk_hIST },
            { PNG_CHUNK_TYPE::tIME, extract_chunk_tIME },
        };

    public:
        FileDataPNG() = default;
        ~FileDataPNG() override = default;

        uint32_t get_type() override { return static_cast<uint32_t>(FileDataType::IMAGE); }
    };
} // fm