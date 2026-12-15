#include <image/file_jpeg.h>


namespace fm
{
    uint64_t FileData_JPEG::ProcessSOF(uint64_t start, uint8_t marker)
    {
        m_header.sof.dctMode = static_cast<EFileDCTMode_JPEG>(marker);
        mp_file->Read(&m_header.sof.length, 8, start);
        start += 8;

        m_header.sof.length = fm::BitHelper::InverseEndianness(&m_header.sof.length);
        m_header.sof.width  = fm::BitHelper::InverseEndianness(&m_header.sof.width);
        m_header.sof.height = fm::BitHelper::InverseEndianness(&m_header.sof.height);

        if (m_header.sof.numComponent > 0)
        {
            m_header.sof.pComponents = new FileJPEGComponent_SOF[m_header.sof.numComponent];
            mp_file->Read(m_header.sof.pComponents, sizeof(FileJPEGComponent_SOF) * m_header.sof.numComponent, start);
            start += sizeof(FileJPEGComponent_SOF) * m_header.sof.numComponent;
        }
        return start;
    }

    uint64_t FileData_JPEG::ProcessDHT(uint64_t start, uint8_t marker)
    {
        m_header.dht.push_back({});
        FileJPEG_DHT& last = m_header.dht.back();

        mp_file->Read(&last.length, 2, start);
        last.length = fm::BitHelper::InverseEndianness(&last.length);

        uint64_t readed = 2;
        while (readed < last.length)
        {
            last.huffmanTables.push_back({});
            FileHuffmanTable_JPEG& huffman_table = last.huffmanTables.back();
            mp_file->Read(&huffman_table, 17, start + 2 + readed);
            huffman_table.numValues = 0;
            for (const uint8_t i : huffman_table.numHuffmanCode)
                huffman_table.numValues += i;
            huffman_table.pValues = new uint8_t[huffman_table.numValues];
            readed += 17 + huffman_table.numValues;
        }
        start += last.length;

        return start;
    }

    uint64_t FileData_JPEG::ProcessDQT(uint64_t start, uint8_t marker)
    {
        m_header.dqt.push_back({});
        FileJPEG_DQT& last = m_header.dqt.back();

        mp_file->Read(&last.length, 2, start);
        last.length = fm::BitHelper::InverseEndianness(&last.length);

        uint64_t readed = 2;
        while (readed < last.length)
        {
            last.quantizationTables.push_back({});
            FileQuantizationTable_JPEG& quantization_table = last.quantizationTables.back();
            mp_file->Read(&quantization_table, 1, start + 2 + readed);
            uint8_t precision  = quantization_table.TablePrecision();
            uint8_t table_size = 64 * (precision + 1);
            for (uint8_t i = 0; i < 64; ++i)
            {
                uint16_t value = 0;
                mp_file->Read(&value, precision, start + 2 + readed + 1 + i);
                if (precision == 1)
                    value = fm::BitHelper::InverseEndianness(&value);
                quantization_table.values[i] = value;
            }
            readed += 1 + table_size;
        }
        start += last.length;

        return start;
    }

    uint64_t FileData_JPEG::ProcessDRI(uint64_t start, uint8_t marker)
    {
        mp_file->Read(&m_header.dri, sizeof(FileJPEG_DRI), start);
        m_header.dri.length          = fm::BitHelper::InverseEndianness(&m_header.dri.length);
        m_header.dri.restartInterval = fm::BitHelper::InverseEndianness(&m_header.dri.restartInterval);
        start += m_header.dri.length;

        return start;
    }

    uint64_t FileData_JPEG::ProcessSOS(uint64_t start, uint8_t marker, FileJPEG_SOS*& ptr)
    {
        m_header.sos.push_back({});
        FileJPEG_SOS& last = m_header.sos.back();

        mp_file->Read(&last.length, 3, start);
        last.length = fm::BitHelper::InverseEndianness(&last.length);
        start += 3;

        last.pComponents = new FileJPEGComponent_SOS[last.numComponent];
        mp_file->Read(last.pComponents, sizeof(FileJPEGComponent_SOS) * last.numComponent, start);
        start += sizeof(FileJPEGComponent_SOS) * last.numComponent;

        mp_file->Read(&last.spectralSelectionStart, 3, start);
        start += 3;

        ptr = &last;
        ptr->segments.emplace_back();

        return start;
    }

    void FileData_JPEG::ProcessRST(uint64_t start, uint8_t marker, FileJPEG_SOS*& ptr)
    {
        ptr->segments.emplace_back();
    }

    uint64_t FileData_JPEG::ProcessAPP(uint64_t start, uint8_t marker)
    {
        m_header.app.push_back({});
        FileJPEG_APP& last = m_header.app.back();

        mp_file->Read(&last.length, 2, start);
        last.length = fm::BitHelper::InverseEndianness(&last.length);
        start += 2;

        if (last.length > 0)
        {
            last.pData = new uint8_t[last.length - 2];
            mp_file->Read(last.pData, last.length - 2, start);
            start += last.length - 2;
        }

        return start;
    }

    uint64_t FileData_JPEG::ProcessCOM(uint64_t start, uint8_t marker)
    {
        m_header.com.push_back({});
        FileJPEG_COM& last = m_header.com.back();

        mp_file->Read(&last.length, 2, start);
        last.length = fm::BitHelper::InverseEndianness(&last.length);
        start += 2;

        if (last.length > 0)
        {
            last.pComment = new char[last.length - 2];
            mp_file->Read(last.pComment, last.length - 2, start);
            start += last.length - 2;
        }

        return start;
    }

    void FileData_JPEG::AddData(uint8_t byte, std::vector<uint8_t>* buffer)
    {
        if (buffer != nullptr)
            buffer->push_back(byte);
    }

    bool FileData_JPEG::Extract()
    {
        uint64_t seeker = 0;
        uint8_t marker  = 0;

        bool started              = false;
        bool is_in_sos            = false;
        FileJPEG_SOS* current_sos = nullptr;
        do
        {
            if (mp_file->EndOfFile(seeker))
                break;

            mp_file->Read(&marker, 1, seeker++);
            if (marker != 0xff)
            {
                if (is_in_sos)
                {
                    AddData(marker, &current_sos->segments.back());
                }
                continue;
            }
            mp_file->Read(&marker, 1, seeker++);
            if (is_in_sos && marker == 0x00)
            {
                AddData(0xFF, &current_sos->segments.back());
                continue;
            }

            if (marker == JPEG_SOI_MARKER)
            {
                started = true;
                continue;
            }
            if (started == false)
                break;

            switch (marker)
            {
                default:
                    break;
                case JPEG_EOI_MARKER:
                    current_sos = nullptr;
                    is_in_sos   = false;
                    return false;
                case FileJPEG_COM::MARKER:
                    seeker = ProcessCOM(seeker, marker);
                    break;
                case FileJPEG_DHT::MARKER:
                    seeker      = ProcessDHT(seeker, marker);
                    current_sos = nullptr;
                    is_in_sos   = false;
                    break;
                case FileJPEG_DQT::MARKER:
                    seeker      = ProcessDQT(seeker, marker);
                    current_sos = nullptr;
                    is_in_sos   = false;
                    break;
                case FileJPEG_DRI::MARKER:
                    seeker      = ProcessDRI(seeker, marker);
                    current_sos = nullptr;
                    is_in_sos   = false;
                    break;
                case FileJPEG_SOS::MARKER:
                    seeker    = ProcessSOS(seeker, marker, current_sos);
                    is_in_sos = true;
                    break;
            }

            if (0xC0 == (marker & 0xf0) && marker != 0xC4 && marker != 0xC8 && marker != 0xCC)
            {
                seeker = ProcessSOF(seeker, marker);
            }
            if (0xD0 <= marker && marker <= 0xD7)
            {
                ProcessRST(seeker, marker, current_sos);
            }
            if (0xE0 == (marker & 0xf0))
            {
                seeker = ProcessAPP(seeker, marker);
            }

        } while (true);

        if (m_header.sof.dctMode == EFileDCTMode_JPEG::UNKNOWN)
        {
            std::cerr << "[ERROR] Unknown DCT Mode !!!" << std::endl;
        }

        return true;
    }

    uint32_t FileData_JPEG::GetType()
    {
        return static_cast<uint32_t>(EFileDataType::IMAGE);
    }
} // namespace fm
