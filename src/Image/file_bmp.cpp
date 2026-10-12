#include "../include/Image/file_bmp.h"



namespace fm {
    uint32_t FileHeaderBMP::get_width() const {
        if (is_core_header())       return abs(core_header->width);
        if (is_info_header() >= 1)  return abs(info_header->info_v1.width);
        return 0;
    }

    uint32_t FileHeaderBMP::get_height() const {
        if (is_core_header())       return abs(core_header->height);
        if (is_info_header() >= 1)  return abs(info_header->info_v1.height);
        return 0;
    }

    uint16_t FileHeaderBMP::get_planes() const {
        if (is_core_header())       return core_header->planes;
        if (is_info_header() >= 1)  return info_header->info_v1.planes;
        return 0;
    }

    uint16_t FileHeaderBMP::get_bits_per_pixel() const {
        if (is_core_header())       return core_header->bits_per_pixel;
        if (is_info_header() >= 1)  return info_header->info_v1.bits_per_pixel;
        return 0;
    }

    bool FileHeaderBMP::is_core_header() const {
        return core_header != nullptr;
    }

    uint8_t FileHeaderBMP::is_info_header() const {
        if (info_header == nullptr) return 0;
        return info_header->version;
    }

    uint64_t FileDataBMP::extract_core_header(uint64_t start) {
        _header.core_header = new FileCOREHeaderBMP();

        _pFile->read(_header.core_header, sizeof(FileCOREHeaderBMP), start);
        start += sizeof(FileCOREHeaderBMP);

        return start;
    }

    uint64_t FileDataBMP::extract_info_header(uint64_t start) {
        _header.info_header = new FileINFOHeaderBMP();

        // Read v1
        _pFile->read(&_header.info_header->info_v1, sizeof(FileINFOv1HeaderBMP), start);
        start += sizeof(FileINFOv1HeaderBMP);
        _header.info_header->version = 1;
        if (_header.header_size < FileINFOHeaderBMP::OFFSET_BY_VERSION[1]) return start;

        // Read v2
        _pFile->read(&_header.info_header->info_v2, sizeof(FileINFOv2HeaderBMP), start);
        start += sizeof(FileINFOv2HeaderBMP);
        _header.info_header->version = 2;
        if (_header.header_size < FileINFOHeaderBMP::OFFSET_BY_VERSION[2]) return start;

        // Read v3
        _pFile->read(&_header.info_header->info_v3, sizeof(FileINFOv3HeaderBMP), start);
        start += sizeof(FileINFOv3HeaderBMP);
        _header.info_header->version = 3;
        if (_header.header_size < FileINFOHeaderBMP::OFFSET_BY_VERSION[3]) return start;

        // Read v4
        _pFile->read(&_header.info_header->info_v4, sizeof(FileINFOv4HeaderBMP), start);
        start += sizeof(FileINFOv4HeaderBMP);
        _header.info_header->version = 4;
        if (_header.header_size < FileINFOHeaderBMP::OFFSET_BY_VERSION[4]) return start;

        // Read v5
        _pFile->read(&_header.info_header->info_v5, sizeof(FileINFOv5HeaderBMP), start);
        start += sizeof(FileINFOv5HeaderBMP);
        _header.info_header->version = 5;
        return start;
    }

    uint64_t FileDataBMP::extract_mask(uint64_t start) {
        if (_header.is_info_header() == 1) {
            if ( _header.info_header->info_v1.compression == 3) {
                _pFile->read(_header.mask, 12, start);
                start += 12;
                _header.use_mask = true;
            }
            if ( _header.info_header->info_v1.compression == 6) {
                _pFile->read(_header.mask, 16, start);
                start += 16;
                _header.use_mask = true;
            }
        }
        return start;
    }

    uint64_t FileDataBMP::extract_color_map(uint64_t start) {
        if (_header.get_bits_per_pixel() <= 8) {
            if (_header.is_core_header()) {
                _header.color_map.byte_per_color = 3;
                _header.color_map.num_color = static_cast<uint32_t>(pow(2.0f, _header.get_bits_per_pixel()));
            } else {
                _header.color_map.byte_per_color = 4;
                _header.color_map.num_color = (
                    _header.info_header->info_v1.num_color_in_palette == 0 ?
                    static_cast<uint32_t>(pow(2.0f, _header.get_bits_per_pixel())) :
                    _header.info_header->info_v1.num_color_in_palette);
            }
            _header.color_map.color_map = new uint8_t[_header.color_map.byte_per_color * _header.color_map.num_color];
            _pFile->read(_header.color_map.color_map, _header.color_map.byte_per_color * _header.color_map.num_color, start);
            start += _header.color_map.byte_per_color * _header.color_map.num_color;
        }
        return start;
    }

    uint64_t FileDataBMP::extract_profile_icc(uint64_t start) {
        if (_header.info_header != nullptr && _header.info_header->version >= 4) {
            if (_header.info_header->info_v4.color_space_type == FileBMP_ColorSpaceType::PROFILE_EMBEDDED) {
                _header.icc_profile.profile_data_size = _header.info_header->info_v5.profile_size;
                _header.icc_profile.profile_data = new uint8_t[_header.icc_profile.profile_data_size];
                _pFile->read(_header.icc_profile.profile_data, _header.icc_profile.profile_data_size, start);
                start += _header.icc_profile.profile_data_size;
            }
            else if (_header.info_header->info_v4.color_space_type == FileBMP_ColorSpaceType::PROFILE_LINKED) {
                uint32_t size = 0;
                char c;
                do {
                    if (_pFile->end_of_file(start + size)) {
                        _header.icc_profile.profile_data_size = 0;
                        return start;
                    }
                    _pFile->read(&c, 1, start + size);
                    size++;
                }
                while (c != '\0');
                _header.icc_profile.profile_data_size = size;
                _header.icc_profile.linked_path = new char[size];
                _pFile->read(_header.icc_profile.linked_path, size, start);
                start += size;
            }
        }
        return start;
    }

    void FileDataBMP::extract_raw_data(uint64_t start) {
        bytes_per_row = static_cast<uint8_t>(static_cast<float>(_header.get_width() * _header.get_bits_per_pixel() + 31) / 32.0f) * 4;
        used_bytes_per_row = static_cast<uint8_t>(static_cast<float>(_header.get_width() * _header.get_bits_per_pixel()) / 8.0f);
        data_size = _header.get_height() * bytes_per_row;
        p_raw_data = new uint8_t[data_size];
        _pFile->read(p_raw_data, data_size, start);
    }

    void FileDataBMP::convert_raw_to_pixels_color_map() const {
        uint8_t pixel_per_byte = 8 / _header.get_bits_per_pixel();
        uint8_t padding = bytes_per_row - used_bytes_per_row;
        uint8_t* byte = p_raw_data;

        for (uint32_t y = 0; y < _header.get_height(); ++y) {
            uint32_t x = 0;
            for (uint32_t i = 0; i < used_bytes_per_row; ++i) {
                uint8_t mask = BitHelper::CreateLeftMask(_header.get_bits_per_pixel()); // ex. bpp = 2 => 11000000

                for (uint32_t j = 0; j < pixel_per_byte; ++j) {
                    BGRA8u& pixel = pixels[y * _header.get_width() + x + j];
                    uint8_t color_map_index = (*byte & mask) >> BitHelper::CountTrailingZeros(mask);
                    mask >>= _header.get_bits_per_pixel();
                    memcpy(&pixel, _header.color_map.color_map + color_map_index * _header.color_map.byte_per_color, _header.color_map.byte_per_color);
                }

                x += pixel_per_byte;
                byte++;
            }
            byte += padding;
        }
    }

    void FileDataBMP::convert_raw_to_pixels_mask() const {
        uint8_t byte_per_pixel = _header.get_bits_per_pixel() / 8;
        uint8_t padding = bytes_per_row - used_bytes_per_row;
        uint8_t* byte = p_raw_data;

        for (uint32_t y = 0; y < _header.get_height(); ++y) {
            for (uint32_t x = 0; x < _header.get_width(); ++x) {
                BGRA8u& pixel = pixels[_header.get_width() * y + x];

                uint32_t raw = 0;
                for (uint8_t i = 0; i < byte_per_pixel; ++i) {
                    uint32_t value = byte[i] << (8 * i);
                    raw += value;
                }

                pixel.R = apply_mask_to_pixel(raw, _header.mask[0]);
                pixel.G = apply_mask_to_pixel(raw, _header.mask[1]);
                pixel.B = apply_mask_to_pixel(raw, _header.mask[2]);
                pixel.A = apply_mask_to_pixel(raw, _header.mask[3]);

                byte += byte_per_pixel;
            }
            byte += padding;
        }
    }

    void FileDataBMP::convert_raw_to_pixels() const {
        uint8_t byte_per_pixel = _header.get_bits_per_pixel() / 8;
        uint8_t padding = bytes_per_row - used_bytes_per_row;
        uint8_t* byte = p_raw_data;

        for (uint32_t y = 0; y < _header.get_height(); ++y) {
            for (uint32_t x = 0; x < _header.get_width(); ++x) {
                BGRA8u& pixel = pixels[_header.get_width() * y + x];
                memcpy(&pixel, byte, byte_per_pixel);
                byte += byte_per_pixel;
            }
            byte += padding;
        }
    }

    bool FileDataBMP::use_rle4() const {
        return _header.get_bits_per_pixel() == 4 && _header.info_header->info_v1.compression == 2;
    }

    bool FileDataBMP::use_rle8() const {
        return _header.get_bits_per_pixel() == 8 && _header.info_header->info_v1.compression == 1;
    }

    void FileDataBMP::extract_pixels(uint64_t start) {
        extract_raw_data(start);

        pixels = new BGRA8u[_header.get_width() * _header.get_height()];
        if (_header.get_bits_per_pixel() <= 8) {
            convert_raw_to_pixels_color_map();
        }
        else {
            if (_header.use_mask) {
                convert_raw_to_pixels_mask();
            }
            else {
                convert_raw_to_pixels();
            }
        }

        delete[] p_raw_data;
        p_raw_data = nullptr;
    }

    void FileDataBMP::extract_pixels_rle4(uint64_t start) {
        pixels = new BGRA8u[_header.get_width() * _header.get_height()];
        BGRA8u* pixel = pixels;
        uint32_t byte_index = 0;

        while (true) {
            uint8_t tuple[2];
            _pFile->read(tuple, 2, start + byte_index);
            byte_index += 2;

            if (tuple[0] > 0) {
                uint8_t value1 = tuple[1] >> 4;
                uint8_t value2 = tuple[1] & 0x0f;

                bool use_value1 = true;
                for (uint8_t i = 0; i < tuple[0]; ++i) {
                    uint8_t used_value = use_value1 ? value1 : value2;
                    memcpy(pixel, _header.color_map.color_map + used_value * _header.color_map.byte_per_color, _header.color_map.byte_per_color);
                    pixel++;
                    use_value1 = !use_value1;
                }
            } else {
                switch (tuple[1]) {
                    case 0x00: {
                        break;
                    }
                    case 0x01: {
                        return;
                    }
                    case 0x02: {
                        uint8_t delta[2];
                        _pFile->read(delta, 2, start + byte_index);
                        byte_index += 2;

                        pixel += delta[1] * _header.get_width() + delta[0];
                        break;
                    }
                    default: {
                        uint8_t nb_byte = (tuple[1] + 1) / 2;
                        bool has_nibble_padding = tuple[1] % 2 == 1;
                        bool has_padding = nb_byte % 2 == 1;

                        for (uint8_t i = 0; i < nb_byte; ++i) {
                            uint8_t color_map_index;
                            _pFile->read(&color_map_index, 1, start + byte_index);
                            byte_index++;
                            uint8_t color_map_index1 = color_map_index >> 4;
                            uint8_t color_map_index2 = color_map_index & 0x0f;

                            memcpy(pixel, _header.color_map.color_map + color_map_index1 * _header.color_map.byte_per_color, _header.color_map.byte_per_color);
                            pixel++;
                            if (i < nb_byte - 1 || !has_nibble_padding) {
                                memcpy(pixel, _header.color_map.color_map + color_map_index2 * _header.color_map.byte_per_color, _header.color_map.byte_per_color);
                                pixel++;
                            }
                        }

                        if (has_padding) {
                            byte_index++;
                        }
                        break;
                    }
                }
            }

        }
    }

    void FileDataBMP::extract_pixels_rle8(uint64_t start) {
        pixels = new BGRA8u[_header.get_width() * _header.get_height()];
        BGRA8u* pixel = pixels;
        uint32_t byte_index = 0;

        while (true) {
            uint8_t tuple[2];
            _pFile->read(tuple, 2, start + byte_index);
            byte_index += 2;

            if (tuple[0] > 0) {
                for (uint8_t i = 0; i < tuple[0]; ++i) {
                    memcpy(pixel, _header.color_map.color_map + tuple[1] * _header.color_map.byte_per_color, _header.color_map.byte_per_color);
                    pixel++;
                }
            } else {
                switch (tuple[1]) {
                    case 0x00: {
                        break;
                    }
                    case 0x01: {
                        return;
                    }
                    case 0x02: {
                        uint8_t delta[2];
                        _pFile->read(delta, 2, start + byte_index);
                        byte_index += 2;

                        pixel += delta[1] * _header.get_width() + delta[0];
                        break;
                    }
                    default: {
                        bool has_padding = tuple[1] % 2 == 1;

                        for (uint8_t i = 0; i < tuple[1]; ++i) {
                            uint8_t color_map_index;
                            _pFile->read(&color_map_index, 1, start + byte_index);
                            byte_index++;

                            memcpy(pixel, _header.color_map.color_map + color_map_index * _header.color_map.byte_per_color, _header.color_map.byte_per_color);
                            pixel++;
                        }

                        if (has_padding) {
                            byte_index++;
                        }
                        break;
                    }
                }
            }

        }
    }


    uint8_t FileDataBMP::apply_mask_to_pixel(uint32_t pixel, uint32_t mask) {
        if (mask == 0) return 0;
        uint8_t shift = fm::BitHelper::CountTrailingZeros(mask);
        uint8_t bit_width = fm::BitHelper::CountSetBits(mask);
        uint32_t raw_value = (pixel & mask) >> shift;
        return fm::BitHelper::ScaleTo255(raw_value, bit_width);
    }

    bool FileDataBMP::extract() {
        uint64_t seeker = 0;

        constexpr uint64_t BMP_HEADER_BYTE_SIZE = 18;
        _pFile->read(&_header, BMP_HEADER_BYTE_SIZE, seeker);
        _header.signature = static_cast<FileBMP_Signature>(BitHelper::InverseEndianness(BitHelper::PointerCast<uint16_t>(&_header.signature)));
        seeker += BMP_HEADER_BYTE_SIZE;
        if (_header.header_size == 12) {
            seeker = extract_core_header(seeker);
        } else {
            seeker = extract_info_header(seeker);
        }

        // mask (if exist)
        seeker = extract_mask(seeker);

        // read color map (if exist)
        seeker = extract_color_map(seeker);

        // read icc profile (if exist)
        seeker = extract_profile_icc(seeker);

        seeker = _header.data_offset;
        if (use_rle8()) {
            extract_pixels_rle8(seeker);
        }
        else if (use_rle4()) {
            extract_pixels_rle4(seeker);
        }
        else {
            extract_pixels(seeker);
        }

        return false;
    }

    uint32_t FileDataBMP::get_type() {
        return static_cast<uint32_t>(FileDataType::IMAGE);
    }
} // fm