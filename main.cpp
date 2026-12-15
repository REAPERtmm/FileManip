#include <filesystem>

#include <raw/zlib_helper.h>
#include <filesystem>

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

    /*
    fm::FileBuffer png_file;
    png_file.open("png/img.png", fm::FileMode::READ_AND_WRITE);
    fm::FileDataPNG png_data;
    png_data.init(&png_file);
    png_file.close();
    */

    /*
    fm::FileBuffer jpeg_file;
    jpeg_file.open("jpg/blue.jpg", fm::FileMode::READ_AND_WRITE);
    fm::FileDataJPEG jpeg_data;
    jpeg_data.init(&jpeg_file);
    jpeg_file.close();
    */

    /*
    fm::FileStream file;
    file.open("bmp/test6_rle4.bmp", fm::FileMode::READ_AND_WRITE);
    fm::FileDataBMP data;
    data.init(&file);
    file.close();
    */

    return 0;
}
