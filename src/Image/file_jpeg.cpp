#include "../include/Image/file_jpeg.h"


namespace fm {
    uint64_t FileDataJPEG::process_sof(uint64_t start, uint8_t marker) {
        _header.sof.dct_mode = static_cast<JPEG_DCT_MODE>(marker);
        _pFile->read(&_header.sof.length, 8, start);
        start += 8;

        _header.sof.length = fm::BitHelper::InverseEndianness(&_header.sof.length);
        _header.sof.width = fm::BitHelper::InverseEndianness(&_header.sof.width);
        _header.sof.height = fm::BitHelper::InverseEndianness(&_header.sof.height);

        if (_header.sof.num_component > 0) {
            _header.sof.components = new FileJPEG_SOF_Component[_header.sof.num_component];
            _pFile->read(_header.sof.components, sizeof(FileJPEG_SOF_Component) * _header.sof.num_component, start);
            start += sizeof(FileJPEG_SOF_Component) * _header.sof.num_component;
        }
        return start;
    }

    uint64_t FileDataJPEG::process_dht(uint64_t start, uint8_t marker) {
        _header.dht.push_back({});
        FileJPEG_DHT& last = _header.dht.back();

        _pFile->read(&last.length, 2, start);
        last.length = fm::BitHelper::InverseEndianness(&last.length);

        uint64_t readed = 2;
        while (readed < last.length) {
            last.huffman_tables.push_back({});
            FileJPEG_HuffmanTable& huffman_table = last.huffman_tables.back();
            _pFile->read(&huffman_table, 17, start + 2 + readed);
            huffman_table.num_values = 0;
            for (const uint8_t i : huffman_table.num_huffman_code) huffman_table.num_values += i;
            huffman_table.values = new uint8_t[huffman_table.num_values];
            readed += 17 + huffman_table.num_values;
        }
        start += last.length;

        return start;
    }

    uint64_t FileDataJPEG::process_dqt(uint64_t start, uint8_t marker) {
        _header.dqt.push_back({});
        FileJPEG_DQT& last = _header.dqt.back();

        _pFile->read(&last.length, 2, start);
        last.length = fm::BitHelper::InverseEndianness(&last.length);

        uint64_t readed = 2;
        while (readed < last.length) {
            last.quantization_tables.push_back({});
            FileJPEG_QuantizationTable& quantization_table = last.quantization_tables.back();
            _pFile->read(&quantization_table, 1, start + 2 + readed);
            uint8_t precision = quantization_table.table_precision();
            uint8_t table_size = 64 * (precision + 1);
            for (uint8_t i = 0; i < 64; ++i) {
                uint16_t value = 0;
                _pFile->read(&value, precision, start + 2 + readed + 1 + i);
                if (precision == 1) value = fm::BitHelper::InverseEndianness(&value);
                quantization_table.values[i] = value;
            }
            readed += 1 + table_size;
        }
        start += last.length;

        return start;
    }

    uint64_t FileDataJPEG::process_dri(uint64_t start, uint8_t marker) {
        _pFile->read(&_header.dri, sizeof(FileJPEG_DRI), start);
        _header.dri.length = fm::BitHelper::InverseEndianness(&_header.dri.length);
        _header.dri.restart_interval = fm::BitHelper::InverseEndianness(&_header.dri.restart_interval);
        start += _header.dri.length;

        return start;
    }

    uint64_t FileDataJPEG::process_sos(uint64_t start, uint8_t marker, FileJPEG_SOS*& ptr) {
        _header.sos.push_back({});
        FileJPEG_SOS& last = _header.sos.back();

        _pFile->read(&last.length, 3, start);
        last.length = fm::BitHelper::InverseEndianness(&last.length);
        start += 3;

        last.components = new FileJPEG_SOS_Component[last.num_component];
        _pFile->read(last.components, sizeof(FileJPEG_SOS_Component) * last.num_component, start);
        start += sizeof(FileJPEG_SOS_Component) * last.num_component;

        _pFile->read(&last.spectral_selection_start, 3, start);
        start += 3;

        ptr = &last;
        ptr->segments.emplace_back();

        return start;
    }

    void FileDataJPEG::process_rst(uint64_t start, uint8_t marker, FileJPEG_SOS*& ptr) {
        ptr->segments.emplace_back();
    }

    uint64_t FileDataJPEG::process_app(uint64_t start, uint8_t marker) {
        _header.app.push_back({});
        FileJPEG_APP& last = _header.app.back();

        _pFile->read(&last.length, 2, start);
        last.length = fm::BitHelper::InverseEndianness(&last.length);
        start += 2;

        if (last.length > 0) {
            last.data = new uint8_t[last.length - 2];
            _pFile->read(last.data, last.length - 2, start);
            start += last.length - 2;
        }

        return start;
    }

    uint64_t FileDataJPEG::process_com(uint64_t start, uint8_t marker) {
        _header.com.push_back({});
        FileJPEG_COM& last = _header.com.back();

        _pFile->read(&last.length, 2, start);
        last.length = fm::BitHelper::InverseEndianness(&last.length);
        start += 2;

        if (last.length > 0) {
            last.comment = new char[last.length - 2];
            _pFile->read(last.comment, last.length - 2, start);
            start += last.length - 2;
        }

        return start;
    }

    void FileDataJPEG::add_data(uint8_t byte, std::vector<uint8_t>* buffer) {
        if (buffer != nullptr)
            buffer->push_back(byte);
    }

    bool FileDataJPEG::extract() {
        uint64_t seeker = 0;
        uint8_t marker = 0;

        bool started = false;
        bool is_in_sos = false;
        FileJPEG_SOS* current_sos = nullptr;
        do {
            if (_pFile->end_of_file(seeker)) break;

            _pFile->read(&marker, 1, seeker++);
            if (marker != 0xff) {
                if (is_in_sos) {
                    add_data(marker, &current_sos->segments.back());
                }
                continue;
            }
            _pFile->read(&marker, 1, seeker++);
            if (is_in_sos && marker == 0x00) {
                add_data(0xFF, &current_sos->segments.back());
                continue;
            }

            if (marker == JPEG_SOI_MARKER) {
                started = true;
                continue;
            }
            if (started == false) break;

            switch (marker) {
                default: break;
                case JPEG_EOI_MARKER:
                    current_sos = nullptr;
                    is_in_sos = false;
                    return false;
                case FileJPEG_COM::MARKER:
                    seeker = process_com(seeker, marker); break;
                case FileJPEG_DHT::MARKER:
                    seeker = process_dht(seeker, marker);
                    current_sos = nullptr;
                    is_in_sos = false;
                    break;
                case FileJPEG_DQT::MARKER:
                    seeker = process_dqt(seeker, marker);
                    current_sos = nullptr;
                    is_in_sos = false;
                    break;
                case FileJPEG_DRI::MARKER:
                    seeker = process_dri(seeker, marker);
                    current_sos = nullptr;
                    is_in_sos = false;
                    break;
                case FileJPEG_SOS::MARKER:
                    seeker = process_sos(seeker, marker, current_sos);
                    is_in_sos = true;
                    break;
            }

            if (0xC0 == (marker & 0xf0) && marker != 0xC4 && marker != 0xC8 && marker != 0xCC) {
                seeker = process_sof(seeker, marker);
            }
            if (0xD0 <= marker && marker <= 0xD7) {
                process_rst(seeker, marker, current_sos);
            }
            if (0xE0 == (marker & 0xf0)) {
                seeker = process_app(seeker, marker);
            }

        } while (true);

        if (_header.sof.dct_mode == JPEG_DCT_MODE::UNKNOWN) {
            std::cerr << "[ERROR] Unknown DCT Mode !!!" << std::endl;
        }

        return true;
    }

    uint32_t FileDataJPEG::get_type() {
        return static_cast<uint32_t>(FileDataType::IMAGE);
    }
} // fm