#include "../include/Image/file_png.h"


namespace fm {
    bool FileDataPNG::check_header_valid() {
        if (_header.signature ^ PNG_SIGNATURE) return false;

        uint32_t png_as_uint32 = *static_cast<uint32_t*>(static_cast<void*>(_header.png));
        png_as_uint32 &= 0x00ffffff;
        if (png_as_uint32 ^ PNG) return false;

        return true;
    }


    bool FileDataPNG::extract() {
        uint64_t seeker = 0;
        _pFile->read(&_header, 8, seeker);
        seeker += 8;
        if (check_header_valid() == false) return true;

        while (_pFile->end_of_file(seeker) == false) {

            FileChunkHeaderPNG chunk{};
            _pFile->read(&chunk, 8, seeker);
            seeker += 8;

            chunk.data_size = BitHelper::InverseEndianness(&chunk.data_size);

            auto* data = new uint8_t[chunk.data_size];
            _pFile->read(data, chunk.data_size, seeker);
            seeker += chunk.data_size;

            _pFile->read(&chunk.CRC, 4, seeker);
            seeker += 4;
            chunk.CRC =  BitHelper::InverseEndianness(&chunk.CRC);

            uint32_t crc = ChecksumHelper::update_crc32(chunk.chunk_type, 4);
            crc = ChecksumHelper::update_crc32(data, chunk.data_size, crc);
            crc = ChecksumHelper::finalize_crc32(crc);

            if (crc != chunk.CRC) {
                delete[] data;
                continue;
            }

            const auto chunk_extract_func = chunk_extract_func_table.at(chunk.chunk_type_enum);
            if (chunk_extract_func != nullptr) {
                chunk_extract_func(*this, data, chunk.data_size);
            }

            chunks_header.push_back(chunk);
            delete[] data;
        }


        return false;
    }

    void FileDataPNG::extract_chunk_IHDR(FileDataPNG& png_data, const uint8_t *data, uint32_t data_size) {
        std::memcpy(&png_data._IHDR, data, std::min<uint64_t>(sizeof(FileChunkPNG_IHDR), data_size));
        png_data._IHDR.width = static_cast<int32_t>(BitHelper::InverseEndianness(BitHelper::PointerCast<uint32_t>(&png_data._IHDR.width)));
        png_data._IHDR.height = static_cast<int32_t>(BitHelper::InverseEndianness(BitHelper::PointerCast<uint32_t>(&png_data._IHDR.height)));
    }

    void FileDataPNG::extract_chunk_PLTE(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        auto* plte = new FileChunkPNG_PLTE();
        plte->palette.resize(data_size / 3);
        std::memcpy(plte->palette.data(), data, data_size);
        png_data._PLTE = plte;
    }

    void FileDataPNG::extract_chunk_IDAT(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        // TODO
        std::cout << "IDAT found but no implementation to read it !" << std::endl;
    }

    void FileDataPNG::extract_chunk_IEND(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) { }

    void FileDataPNG::extract_chunk_tRNS(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        auto* tRNS = new FileChunkPNG_tRNS();
        tRNS->color_type = png_data._IHDR.color_type;

        if (tRNS->color_type == PNG_COLOR_TYPE::GRAYSCALE) {
            std::memcpy(&tRNS->gray_value, data, 2);
        }
        else if (tRNS->color_type == PNG_COLOR_TYPE::TRUE_COLOR) {
            std::memcpy(&tRNS->rgb_value, data, sizeof(RGB16u));
        }
        else if (tRNS->color_type == PNG_COLOR_TYPE::INDEXED) {
            tRNS->palette_indices.resize(data_size);
            std::memcpy(tRNS->palette_indices.data(), data, data_size);
        }
        else {
            std::cerr << "Invalid Color Type (" << static_cast<uint8_t>(tRNS->color_type) << ") in tRNS" << std::endl;
            delete tRNS;
            return;
        }

        png_data._tRNS = tRNS;
    }

    void FileDataPNG::extract_chunk_gAMA(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        auto* gAMA = new FileChunkPNG_gAMA();
        std::memcpy(&gAMA->gamma, data, 4);
        png_data._gAMA = gAMA;
    }

    void FileDataPNG::extract_chunk_cHRM(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        auto* cHRM = new FileChunkPNG_cHRM();
        std::memcpy(&cHRM->white_point_x, data, 4 * 8);
        png_data._cHRM = cHRM;
    }

    void FileDataPNG::extract_chunk_sRGB(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        auto* sRGB = new FileChunkPNG_sRGB();
        std::memcpy(&sRGB->intent, data, 1);
        png_data._sRGB = sRGB;
    }

    void FileDataPNG::extract_chunk_iCCP(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        auto* iCCP = new FileChunkPNG_iCCP();
        uint64_t seeker = 0;
        BitReader r;
        r.Reset(data);
        iCCP->profile_name = r.ReadAsString();
        seeker += iCCP->profile_name.size();
        iCCP->compression_method = data[seeker];
        seeker++;
        const uint64_t profile_size = data_size - seeker;
        iCCP->compressed_profile.resize(profile_size);

        std::memcpy(iCCP->compressed_profile.data(), data + seeker, profile_size);
        png_data._iCCP = iCCP;
    }

    void FileDataPNG::extract_chunk_tEXt(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        png_data._tEXt.push_back({});
        FileChunkPNG_tEXt& tEXt = png_data._tEXt.back();
        uint64_t seeker = 0;
        BitReader r;
        r.Reset(data);
        tEXt.keyword = r.ReadAsString();
        seeker += tEXt.keyword.size();
        tEXt.text.resize(data_size - seeker);
        std::memcpy(tEXt.text.data(), data + seeker, data_size - seeker);
    }

    void FileDataPNG::extract_chunk_zTXt(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        png_data._zTXt.push_back({});
        FileChunkPNG_zTXt& zTXt = png_data._zTXt.back();
        uint64_t seeker = 0;
        BitReader r;
        r.Reset(data);
        zTXt.keyword = r.ReadAsString();
        seeker += zTXt.keyword.size();
        zTXt.compression_method = data[seeker];
        seeker++;
        zTXt.compressed_text.resize(data_size - seeker);
        std::memcpy(zTXt.compressed_text.data(), data + seeker, data_size - seeker);
    }

    void FileDataPNG::extract_chunk_iTXt(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        // TODO
        std::cout << "iTXt found but no implementation to read it !" << std::endl;
    }

    void FileDataPNG::extract_chunk_bKGD(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        auto* bKGD = new FileChunkPNG_bKGD();
        bKGD->color_type = png_data._IHDR.color_type;

        if (bKGD->color_type == PNG_COLOR_TYPE::GRAYSCALE || bKGD->color_type == PNG_COLOR_TYPE::GRAYSCALE_ALPHA) {
            std::memcpy(&bKGD->gray_value, data, 2);
        }
        else if (bKGD->color_type == PNG_COLOR_TYPE::TRUE_COLOR || bKGD->color_type == PNG_COLOR_TYPE::TRUE_COLOR_ALPHA) {
            std::memcpy(&bKGD->rgb_value, data, sizeof(RGB16u));
        }
        else if (bKGD->color_type == PNG_COLOR_TYPE::INDEXED) {
            std::memcpy(&bKGD->palette_index, data, 1);
        }
        else {
            std::cerr << "Invalid Color Type (" << static_cast<uint8_t>(bKGD->color_type) << ") in bKGD" << std::endl;
            delete bKGD;
            return;
        }

        png_data._bKGD = bKGD;
    }

    void FileDataPNG::extract_chunk_pHYs(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        auto* pHYs = new FileChunkPNG_pHYs();
        std::memcpy(&pHYs->pixel_per_unit_x, data, 9);
        png_data._pHYs = pHYs;
    }

    void FileDataPNG::extract_chunk_sBIT(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        auto* sBIT = new FileChunkPNG_sBIT();
        sBIT->color_type = png_data._IHDR.color_type;

        uint32_t to_read;
        switch (sBIT->color_type) {
            case PNG_COLOR_TYPE::GRAYSCALE:
                to_read = 1;
                break;
            case PNG_COLOR_TYPE::GRAYSCALE_ALPHA:
                to_read = 2;
                break;
            case PNG_COLOR_TYPE::TRUE_COLOR:
            case PNG_COLOR_TYPE::INDEXED:
                to_read = 3;
                break;
            case PNG_COLOR_TYPE::TRUE_COLOR_ALPHA:
                to_read = 4;
                break;
            default:
                std::cerr << "Invalid Color Type (" << static_cast<uint8_t>(sBIT->color_type) << ") in bKGD" << std::endl;
                delete sBIT;
                return;
        }
        std::memcpy(&sBIT->gray_value, data, to_read);
        png_data._sBIT = sBIT;
    }

    void FileDataPNG::extract_chunk_sPLT(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        png_data._sPLT.push_back({});
        FileChunkPNG_sPLT& sPLT = png_data._sPLT.back();
        uint64_t seeker = 0;
        BitReader r;
        r.Reset(data);
        sPLT.name = r.ReadAsString();
        seeker += sPLT.name.size();
        sPLT.sample_depth = data[seeker];
        seeker++;
        const uint32_t entry_size = sPLT.sample_depth / 2 + 2;
        const uint32_t entries_size = data_size - seeker;
        sPLT.entry_count = entries_size / entry_size;
        sPLT.entries = new uint8_t[entries_size];
        std::memcpy(sPLT.entries, data + seeker, entries_size);
    }

    void FileDataPNG::extract_chunk_hIST(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        if (png_data._PLTE == nullptr) return;
        auto* hIST = new FileChunkPNG_hIST();
        hIST->plte = png_data._PLTE;

        hIST->frequencies.resize(data_size / 2);
        std::memcpy(hIST->frequencies.data(), data, data_size);

        png_data._hIST = hIST;
    }

    void FileDataPNG::extract_chunk_tIME(FileDataPNG &png_data, const uint8_t *data, uint32_t data_size) {
        auto* tIME = new FileChunkPNG_tIME();
        std::memcpy(tIME, data, 7);
        png_data._tIME = tIME;
    }
} // fm