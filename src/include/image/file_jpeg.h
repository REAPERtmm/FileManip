#pragma once
#include <array>
#include <vector>

#include <file/file_data.h>
#include <tool/bit_helper.h>

namespace fm
{

#pragma pack(push, 1)
    struct FileJPEGComponent_SOF
    {
        uint8_t componentId;
        uint8_t samplingFactor;
        uint8_t quantizationTableId;
    };

    struct FileJPEGComponent_SOS
    {
        [[nodiscard]] uint8_t TableDc() const { return tableDcAc >> 4; }
        [[nodiscard]] uint8_t TableAc() const { return tableDcAc & 0x0f; }
        uint8_t componentId;
        uint8_t tableDcAc;
    };

    enum class EFileDCTMode_JPEG : uint8_t
    {
        UNKNOWN                             = 0x00,
        BASE                                = 0xC0,
        SEQUENTIAL                          = 0xC1,
        PROGRESSIVE                         = 0xC2,
        LOSSLESS                            = 0xC3,
        DIFFERENTIAL_SEQUENTIAL             = 0xC5,
        DIFFERENTIAL_PROGRESSIVE            = 0xC6,
        DIFFERENTIAL_LOSSLESS               = 0xC7,
        EXTENDED_SEQUENTIAL_ARITHMETIC      = 0xC9,
        PROGRESSIVE_ARITHMETIC              = 0xCA,
        LOSSLESS_ARITHMETIC                 = 0xCB,
        DIFFERENTIAL_SEQUENTIAL_ARITHMETIC  = 0xCD,
        DIFFERENTIAL_PROGRESSIVE_ARITHMETIC = 0xCE,
        DIFFERENTIAL_LOSSLESS_ARITHMETIC    = 0xCF,
    };
    struct FileJPEG_SOF
    {
        uint16_t length;
        uint8_t precision;
        uint16_t height;
        uint16_t width;
        uint8_t numComponent;
        FileJPEGComponent_SOF* pComponents;
        EFileDCTMode_JPEG dctMode = EFileDCTMode_JPEG::UNKNOWN;
    };

    struct FileHuffmanTable_JPEG
    {
        [[nodiscard]] uint8_t TableClass() const { return tableInfo >> 4; }
        [[nodiscard]] uint8_t TableId() const { return tableInfo & 0x0f; }
        uint8_t tableInfo;
        uint8_t numHuffmanCode[16];
        uint8_t* pValues;
        uint32_t numValues;
    };

    struct FileJPEG_DHT
    {
        static constexpr uint8_t MARKER = 0xC4;
        uint16_t length;
        std::vector<FileHuffmanTable_JPEG> huffmanTables;
    };

    struct FileQuantizationTable_JPEG
    {
        [[nodiscard]] uint8_t TablePrecision() const { return tableInfo >> 4; }
        [[nodiscard]] uint8_t TableId() const { return tableInfo & 0x0f; }
        uint8_t tableInfo;
        std::array<uint16_t, 64> values;
    };

    struct FileJPEG_DQT
    {
        static constexpr uint8_t MARKER = 0xD8;
        uint16_t length;
        std::vector<FileQuantizationTable_JPEG> quantizationTables;
    };

    struct FileJPEG_DRI
    {
        static constexpr uint8_t MARKER = 0xDD;
        uint16_t length;
        uint16_t restartInterval;
    };

    struct FileJPEG_SOS
    {
        static constexpr uint8_t MARKER = 0xDA;
        uint16_t length;
        uint8_t numComponent;
        FileJPEGComponent_SOS* pComponents;
        uint8_t spectralSelectionStart;
        uint8_t spectralSelectionEnd;
        uint8_t successiveApproximation;
        std::vector<std::vector<uint8_t>> segments;
    };

    struct FileJPEG_APP
    {
        static constexpr uint8_t MARKER = 0xE0;
        uint16_t length                 = 0;
        uint8_t* pData                  = nullptr;
    };

    struct FileJPEG_COM
    {
        static constexpr uint8_t MARKER = 0xFE;
        uint16_t length                 = 0;
        char* pComment                  = nullptr;
    };

    struct FileFrame_JPEG
    {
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


    class FileData_JPEG : public FileData<FileFrame_JPEG>
    {
        uint64_t ProcessSOF(uint64_t start, uint8_t marker);
        uint64_t ProcessDHT(uint64_t start, uint8_t marker);
        uint64_t ProcessDQT(uint64_t start, uint8_t marker);
        uint64_t ProcessDRI(uint64_t start, uint8_t marker);
        uint64_t ProcessSOS(uint64_t start, uint8_t marker, FileJPEG_SOS*& ptr);
        uint64_t ProcessAPP(uint64_t start, uint8_t marker);
        uint64_t ProcessCOM(uint64_t start, uint8_t marker);

        static void ProcessRST(uint64_t start, uint8_t marker, FileJPEG_SOS*& ptr);
        static void AddData(uint8_t byte, std::vector<uint8_t>* buffer);

    public:
        FileData_JPEG()           = default;
        ~FileData_JPEG() override = default;

        bool Extract() override;
        uint32_t GetType() override;
    };

} // namespace fm
