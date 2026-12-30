#include <image/png/file_png.h>

#include <utility>

#include <compression/zlib_helper.h>
#include <helper/text_helper.h>
#include <image/png/chunk_png.h>

namespace fm
{
    namespace
    {
        // tEXt et zTXt sont en Latin-1 d'après la spécification

        EFileError ReadCommentTEXT(const std::vector<uint8_t>& data, std::vector<Comment>& output)
        {
            // mot-clé, '\0', texte
            const std::string keyword   = TextHelper::ReadNullTerminated(data.data(), data.size());
            const uint64_t keyword_size = keyword.size() + 1;
            if (keyword_size > data.size())
                return HANDLE_ERROR(EFileError::INVALID_FORMAT);

            const std::string text(data.begin() + keyword_size, data.end());
            output.emplace_back(TextHelper::ConvertLatin1ToUTF8(keyword), TextHelper::ConvertLatin1ToUTF8(text));
            return EFileError::OK;
        }

        EFileError ReadCommentZTXT(const std::vector<uint8_t>& data, std::vector<Comment>& output)
        {
            // Plus petit flux ZLIB possible : 2 octets d'en-tête, 2 de données et 4 de checksum
            constexpr uint64_t MIN_ZLIB_SIZE = 8;

            // mot-clé, '\0', méthode de compression, texte compressé
            const std::string keyword = TextHelper::ReadNullTerminated(data.data(), data.size());
            const uint64_t text_start = keyword.size() + 2;
            if (text_start + MIN_ZLIB_SIZE > data.size() || data[text_start - 1] != 0)
                return HANDLE_ERROR(EFileError::INVALID_FORMAT);

            uint8_t* buffer            = nullptr;
            const uint64_t buffer_size = Helper_ZLIB::DecompressZLIB(data.data() + text_start, data.size() - text_start, &buffer);
            if (buffer == nullptr)
                return HANDLE_ERROR(EFileError::INVALID_FORMAT);

            const std::string text(BitHelper::PointerCast<char>(buffer), buffer_size);
            delete[] buffer;
            output.emplace_back(TextHelper::ConvertLatin1ToUTF8(keyword), TextHelper::ConvertLatin1ToUTF8(text));
            return EFileError::OK;
        }
    } // namespace

    EFileError FileData_PNG::Extract()
    {
        m_header   = {};
        m_meta     = {};
        m_image    = {};
        m_comments = {};

        uint64_t seeker  = 0;
        EFileError error = Header_PNG::ReadSignature(*mp_file, seeker);
        if (error != EFileError::OK)
            return error;

        ImageChunks_PNG image_chunks;
        std::vector<Comment> comments;
        bool has_header = false;

        while (mp_file->EndOfFile(seeker) == false)
        {
            Chunk_PNG chunk;
            error = chunk.Read(*mp_file, seeker);
            if (error != EFileError::OK)
                return error;
            if (chunk.IsValid() == false)
                continue;

            const uint8_t* data             = chunk.data.data();
            const uint32_t data_size        = static_cast<uint32_t>(chunk.data.size());
            const EColorType_PNG color_type = m_header.ihdr.colorType;

            switch (chunk.type)
            {
                case EChunkType_PNG::IHDR:
                    has_header = m_header.ihdr.Read(data, data_size);
                    break;
                case EChunkType_PNG::PLTE:
                    if (Chunk_PLTE plte; plte.Read(data, data_size))
                        image_chunks.plte = std::move(plte);
                    break;
                case EChunkType_PNG::TRNS:
                    if (Chunk_TRNS trns; trns.Read(data, data_size, color_type))
                        image_chunks.trns = std::move(trns);
                    break;
                case EChunkType_PNG::IDAT:
                    // TODO: accumuler les données, puis les décompresser et retirer les filtres de ligne
                    break;
                case EChunkType_PNG::IEND:
                    break;
                // Un commentaire illisible est signalé puis ignoré : il n'empêche pas de lire le fichier
                case EChunkType_PNG::TEXT:
                    ReadCommentTEXT(chunk.data, comments);
                    break;
                case EChunkType_PNG::ZTXT:
                    ReadCommentZTXT(chunk.data, comments);
                    break;
                case EChunkType_PNG::ITXT:
                    // TODO: lire iTXt (déjà en UTF-8, compression facultative)
                    break;
                default:
                    m_meta.ReadChunk(chunk, color_type);
                    break;
            }
        }

        if (has_header == false)
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);

        m_image    = ImageData(m_header.ihdr.width, m_header.ihdr.height);
        m_comments = CommentData(std::move(comments));
        return EFileError::OK;
    }
} // namespace fm
