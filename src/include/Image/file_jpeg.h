#pragma once
#include <array>
#include <vector>

#include "../File/filedata.h"
#include "Tool/bit_helper.h"

namespace fm {

#pragma pack(push, 1)
    struct FileJPEG_SOF_Component {
        uint8_t component_id;
        uint8_t sampling_factor;
        uint8_t quantization_table_id;
    };

    struct FileJPEG_SOS_Component {
        [[nodiscard]] uint8_t table_dc() const { return table_dc_ac >> 4; }
        [[nodiscard]] uint8_t table_ac() const { return table_dc_ac & 0x0f; }
        uint8_t component_id;
        uint8_t table_dc_ac;
    };

    enum class JPEG_DCT_MODE : uint8_t {
        UNKNOWN = 0x00,
        BASE = 0xC0,
        SEQUENTIAL = 0xC1,
        PROGRESSIVE = 0xC2,
        LOSSLESS = 0xC3,
        DIFFERENTIAL_SEQUENTIAL = 0xC5,
        DIFFERENTIAL_PROGRESSIVE = 0xC6,
        DIFFERENTIAL_LOSSLESS = 0xC7,
        EXTENDED_SEQUENTIAL_ARITHMETIC = 0xC9,
        PROGRESSIVE_ARITHMETIC = 0xCA,
        LOSSLESS_ARITHMETIC = 0xCB,
        DIFFERENTIAL_SEQUENTIAL_ARITHMETIC = 0xCD,
        DIFFERENTIAL_PROGRESSIVE_ARITHMETIC = 0xCE,
        DIFFERENTIAL_LOSSLESS_ARITHMETIC = 0xCF,
    };
    struct FileJPEG_SOF {
        uint16_t length;
        uint8_t precision;
        uint16_t height;
        uint16_t width;
        uint8_t num_component;
        FileJPEG_SOF_Component* components;
        JPEG_DCT_MODE dct_mode = JPEG_DCT_MODE::UNKNOWN;
    };

    struct FileJPEG_HuffmanTable {
        [[nodiscard]] uint8_t table_class() const { return table_info >> 4;  }
        [[nodiscard]] uint8_t table_id() const { return table_info & 0x0f; }
        uint8_t table_info;
        uint8_t num_huffman_code[16];
        uint8_t* values;
        uint32_t num_values;
    };

    struct FileJPEG_DHT {
        static constexpr uint8_t MARKER = 0xC4;
        uint16_t length;
        std::vector<FileJPEG_HuffmanTable> huffman_tables;
    };

    struct FileJPEG_QuantizationTable {
        [[nodiscard]] uint8_t table_precision() const { return table_info >> 4;  }
        [[nodiscard]] uint8_t table_id() const { return table_info & 0x0f; }
        uint8_t table_info;
        std::array<uint16_t, 64> values;
    };

    struct FileJPEG_DQT {
        static constexpr uint8_t MARKER = 0xD8;
        uint16_t length;
        std::vector<FileJPEG_QuantizationTable> quantization_tables;
    };

    struct FileJPEG_DRI {
        static constexpr uint8_t MARKER = 0xDD;
        uint16_t length;
        uint16_t restart_interval;
    };

    struct FileJPEG_SOS {
        static constexpr uint8_t MARKER = 0xDA;
        uint16_t length;
        uint8_t num_component;
        FileJPEG_SOS_Component* components;
        uint8_t spectral_selection_start;
        uint8_t spectral_selection_end;
        uint8_t successive_approximation;
        std::vector<std::vector<uint8_t>> segments;
    };

    struct FileJPEG_APP {
        static constexpr uint8_t MARKER = 0xE0;
        uint16_t length = 0;
        uint8_t* data = nullptr;
    };

    struct FileJPEG_COM {
        static constexpr uint8_t MARKER = 0xFE;
        uint16_t length = 0;
        char* comment = nullptr;
    };

    struct FileJPEG_FRAME {
        FileJPEG_SOF sof;
        std::vector<FileJPEG_DHT> dht;
        std::vector<FileJPEG_DQT> dqt;
        FileJPEG_DRI dri;
        std::vector<FileJPEG_SOS> sos;
        std::vector<FileJPEG_APP> app;
        std::vector<FileJPEG_COM> com;
    };

#pragma pack(pop)

    constexpr uint16_t JPEG_SOI_MARKER = 0xD8;
    constexpr uint16_t JPEG_EOI_MARKER = 0xD9;


    class FileDataJPEG : public FileData<FileJPEG_FRAME>{
        uint64_t process_sof(uint64_t start, uint8_t marker);
        uint64_t process_dht(uint64_t start, uint8_t marker);
        uint64_t process_dqt(uint64_t start, uint8_t marker);
        uint64_t process_dri(uint64_t start, uint8_t marker);
        uint64_t process_sos(uint64_t start, uint8_t marker, FileJPEG_SOS*& ptr);
        uint64_t process_app(uint64_t start, uint8_t marker);
        uint64_t process_com(uint64_t start, uint8_t marker);

        static void process_rst(uint64_t start, uint8_t marker, FileJPEG_SOS*& ptr);
        static void add_data(uint8_t byte, std::vector<uint8_t>* buffer);
    public:

        FileDataJPEG() = default;
        ~FileDataJPEG() override = default;

        bool extract() override;
        uint32_t get_type() override;

    };

} // fm