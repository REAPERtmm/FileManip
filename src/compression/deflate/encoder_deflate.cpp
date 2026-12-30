#include <compression/deflate/encoder_deflate.h>

#include <algorithm>

namespace fm
{
    namespace
    {
        void WriteBlockHeader(BitWriter& writer, bool is_final, EBlockType_DEFLATE type)
        {
            writer.WriteBit(is_final);
            writer.WriteBitsLSB(static_cast<uint64_t>(type), 2);
        }
    } // namespace

    Encoder_DEFLATE::Encoder_DEFLATE(std::span<const uint8_t> input) : m_input(input)
    {
    }

    EFileError Encoder_DEFLATE::Encode(std::vector<uint8_t>& output, EBlockType_DEFLATE type) const
    {
        output.clear();
        BitWriter writer;

        switch (type)
        {
            case EBlockType_DEFLATE::STORED:
                EncodeStored(writer);
                break;
            case EBlockType_DEFLATE::HUFFMAN_FIXED:
            {
                WriteBlockHeader(writer, true, type);
                const EFileError error = EncodeHuffman(writer, Table_DEFLATE::GetFixedLiteralTable());
                if (error != EFileError::OK)
                    return error;
                break;
            }
            default:
                // TODO: HUFFMAN_DYNAMIC : calculer les longueurs selon la fréquence des symboles, puis les transmettre
                return HANDLE_ERROR(EFileError::NOT_SUPPORTED);
        }

        output.assign(writer.Data(), writer.Data() + writer.BytesWritten());
        return EFileError::OK;
    }

    void Encoder_DEFLATE::EncodeStored(BitWriter& writer) const
    {
        // Un bloc contient au plus 65535 octets. Une entrée vide donne un seul bloc, vide.
        std::span<const uint8_t> remaining = m_input;
        do
        {
            const std::span<const uint8_t> block = remaining.first(std::min<uint64_t>(remaining.size(), Table_DEFLATE::MAX_STORED_SIZE));
            remaining                            = remaining.subspan(block.size());

            WriteBlockHeader(writer, remaining.empty(), EBlockType_DEFLATE::STORED);
            writer.AlignToByte();
            writer.WriteBitsLSB(block.size(), 16);
            writer.WriteBitsLSB(block.size() ^ 0xFFFF, 16);
            for (const uint8_t byte : block)
            {
                writer.WriteBitsLSB(byte, 8);
            }
        } while (remaining.empty() == false);
    }

    EFileError Encoder_DEFLATE::EncodeHuffman(BitWriter& writer, const HuffmanTable& literal_table) const
    {
        // TODO: LZ77 : remplacer les répétitions par des couples (longueur, distance)
        for (const uint8_t byte : m_input)
        {
            const EFileError error = literal_table.WriteSymbol(writer, byte);
            if (error != EFileError::OK)
                return error;
        }
        return literal_table.WriteSymbol(writer, Table_DEFLATE::END_OF_BLOCK);
    }
} // namespace fm
