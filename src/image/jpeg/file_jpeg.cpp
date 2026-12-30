#include <image/jpeg/file_jpeg.h>

#include <iostream>
#include <utility>

#include <helper/bit_helper.h>
#include <helper/text_helper.h>
#include <image/jpeg/segment_jpeg.h>

namespace fm
{
    namespace
    {
        constexpr uint8_t SOI_MARKER = 0xD8;
        constexpr uint8_t EOI_MARKER = 0xD9;
        constexpr uint8_t COM_MARKER = 0xFE;

        uint64_t ReadComment(BaseFile& file, uint64_t start, std::vector<Comment>& output)
        {
            uint16_t length = 0;
            file.Read(&length, 2, start);
            length = BitHelper::InverseEndianness(&length);
            start += 2;
            if (length < 2)
                return start;

            std::string text(length - 2, '\0');
            if (text.empty() == false && file.Read(text.data(), text.size(), start) != EFileError::OK)
                return start + text.size();
            start += text.size();

            // Le JPEG n'impose aucun encodage : on garde l'UTF-8 valide, sinon on suppose du Latin-1
            text = TextHelper::TrimNull(text);
            if (TextHelper::IsValidUTF8(text) == false)
                text = TextHelper::ConvertLatin1ToUTF8(text);
            output.emplace_back("", text);
            return start;
        }
    } // namespace

    EFileError FileData_JPEG::Extract()
    {
        m_header   = {};
        m_meta     = {};
        m_image    = {};
        m_comments = {};

        ImageSegments_JPEG image_segments;
        std::vector<Comment> comments;

        uint64_t seeker = 0;
        uint8_t marker  = 0;
        bool started    = false;
        bool is_in_sos  = false; // les octets lus sont des données compressées du dernier SOS

        while (mp_file->EndOfFile(seeker) == false)
        {
            mp_file->Read(&marker, 1, seeker++);
            if (marker != 0xff)
            {
                if (is_in_sos)
                    image_segments.sos.back().segments.back().push_back(marker);
                continue;
            }
            if (mp_file->Read(&marker, 1, seeker++) != EFileError::OK)
                break;
            if (is_in_sos && marker == 0x00)
            {
                image_segments.sos.back().segments.back().push_back(0xFF);
                continue;
            }

            if (marker == SOI_MARKER)
            {
                started = true;
                continue;
            }
            if (started == false)
                break;

            if (marker == EOI_MARKER)
            {
                if (m_header.sof.modeDCT == EModeDCT_JPEG::UNKNOWN)
                    break;

                // TODO: décoder image_segments (Huffman, quantification, DCT inverse, YCbCr vers RGB)
                m_image    = ImageData(m_header.sof.width, m_header.sof.height);
                m_comments = CommentData(std::move(comments));
                return EFileError::OK;
            }

            if (marker == COM_MARKER)
            {
                seeker = ReadComment(*mp_file, seeker, comments);
            }
            else if (marker == Segment_DHT::MARKER)
            {
                seeker    = image_segments.dht.emplace_back().Read(*mp_file, seeker);
                is_in_sos = false;
            }
            else if (marker == Segment_DQT::MARKER)
            {
                seeker    = image_segments.dqt.emplace_back().Read(*mp_file, seeker);
                is_in_sos = false;
            }
            else if (marker == Segment_DRI::MARKER)
            {
                seeker    = image_segments.dri.Read(*mp_file, seeker);
                is_in_sos = false;
            }
            else if (marker == Segment_SOS::MARKER)
            {
                seeker    = image_segments.sos.emplace_back().Read(*mp_file, seeker);
                is_in_sos = true;
            }
            else if (Segment_SOF::IsMarker(marker))
            {
                seeker = m_header.sof.Read(*mp_file, seeker, marker);
            }
            else if (0xD0 <= marker && marker <= 0xD7) // RST : nouvelle portion de données
            {
                if (is_in_sos)
                    image_segments.sos.back().segments.emplace_back();
            }
            else if ((marker & 0xf0) == Segment_APP::MARKER)
            {
                seeker = m_meta.app.emplace_back().Read(*mp_file, seeker);
            }
        }

        return HANDLE_ERROR(EFileError::INVALID_FORMAT);
    }
} // namespace fm
