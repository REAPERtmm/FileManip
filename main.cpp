#include "file/stream/file_buffer.h"
#include "file/stream/file_stream.h"

#include <filesystem>

#include <compression/zlib_helper.h>
#include <image/bmp/file_bmp.h>
#include <image/png/file_png.h>
#include <image/jpeg/file_jpeg.h>

int main(int argc, char* argv[])
{
    const char* data      = "Quand le chat n'est pas la, les souris dancent.";
    const uint64_t length = std::strlen(data);

    uint8_t* output;
    uint64_t size = fm::Helper_ZLIB::CompressZLIB(fm::BitHelper::PointerCast<uint8_t>(data), length, &output);

    if (size == 0)
    {
        std::cerr << "Failed to compress DATA" << std::endl;
        return 1;
    }
    std::cout << "DATA successfully compressed from " << length << " bytes to " << size << " bytes" << std::endl;

    uint8_t* buffer;
    uint64_t buffer_size = fm::Helper_ZLIB::DecompressZLIB(output, size, &buffer);
    if (buffer_size == 0)
    {
        std::cerr << "Failed to decompress datas" << std::endl;
        return 1;
    }
    std::cout.write(fm::BitHelper::PointerCast<const char>(buffer), static_cast<int64_t>(buffer_size));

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
