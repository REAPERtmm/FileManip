#include <filesystem>

#include <file/stream/file_buffer.h>
#include <file/stream/file_stream.h>

#include <compression/zlib/decoder_zlib.h>
#include <compression/zlib/encoder_zlib.h>

#include <image/jpeg/file_jpeg.h>
#include <image/bmp/file_bmp.h>
#include <image/png/file_png.h>

int main(int argc, char* argv[])
{
    const std::string text = "abracadabraabracadabraabracadabraabracadabraabracadabraabracadabra";
    const std::span data(fm::BitHelper::PointerCast<uint8_t>(text.data()), text.size());

    fm::BitWriter compressed;
    if (fm::Encoder_ZLIB(data).Encode(compressed, fm::EBlockType_DEFLATE::HUFFMAN_DYNAMIC) != fm::EFileError::OK)
    {
        std::cerr << "Failed to compress DATA" << std::endl;
        return 1;
    }
    std::cout << "DATA successfully compressed from " << data.size() << " bytes to " << compressed.BytesWritten() << " bytes" << std::endl;


    std::vector<uint8_t> decompressed;
    if (fm::Decoder_ZLIB({ compressed.Data(), compressed.BytesWritten() }).Decode(decompressed) != fm::EFileError::OK)
    {
        std::cerr << "Failed to decompress datas" << std::endl;
        return 1;
    }
    std::cout.write(fm::BitHelper::PointerCast<const char>(decompressed.data()), static_cast<int64_t>(decompressed.size()));

    /*
    std::filesystem::path resource_dir{RESOURCES_DIR};

    auto path = (resource_dir / "sample" / "09_final_multibloc.zlib").generic_string();
    fm::FileBuffer sample_file;
    if (sample_file.open(path.c_str(), fm::FileMode::READ_AND_WRITE) != fm::EFileError::OK) {
        return 1;
    };
    uint8_t* buffer;
    uint64_t buffer_size = fm::ZLIB_Helper::DecompressZLIB(sample_file.data(), sample_file.get_file_byte_size(), &buffer);
    std::cout.write(fm::BitHelper::PointerCast<const char>(buffer), buffer_size);
    if (buffer_size == 0) {
        std::cerr << "Failed to decompress datas" << std::endl;
        return 1;
    }
    */

    std::cout << "\n\n"
              << "Processing PNG" << std::endl;
    fm::FileStream png_file;
    png_file.Open("../resources/png/img.png", fm::EFileMode::READ_AND_WRITE);
    fm::FileData_PNG png_data;
    png_data.Init(&png_file);
    png_file.Close();


    std::cout << "\n\n"
              << "Processing JPEG" << std::endl;
    fm::FileBuffer jpeg_file;
    jpeg_file.Open("../resources/jpg/img.jpg", fm::EFileMode::READ_AND_WRITE);
    fm::FileData_JPEG jpeg_data;
    jpeg_data.Init(&jpeg_file);
    jpeg_file.Close();


    std::cout << "\n\n"
              << "Processing BMP" << std::endl;
    fm::FileStream bmp_file;
    bmp_file.Open("../resources/bmp/test4.bmp", fm::EFileMode::READ_AND_WRITE);
    fm::FileData_BMP bmp_data;
    bmp_data.Init(&bmp_file);
    bmp_file.Close();

    return 0;
}
