#include "rar_input.h"

static const size_t INPUT_BUFFER_SIZE = 64 * 1024;

RarInput::RarInput(ArchiveParts &parts)
    : m_parts(parts), m_piece(0), m_piece_position(0), m_buffer(INPUT_BUFFER_SIZE), m_position(0), m_buffered(0), m_bits(0), m_bit_count(0), m_bits_read(0),
      m_missing_bytes(0)
{
}

void RarInput::Open(const std::vector<RarPiece> &pieces)
{
    m_pieces = pieces;
    m_piece = 0;
    m_piece_position = 0;
    m_position = 0;
    m_buffered = 0;
    m_bits = 0;
    m_bit_count = 0;
    m_bits_read = 0;
    m_missing_bytes = 0;
}

size_t RarInput::ReadBytes(void *data, size_t size)
{
    size_t done = 0;
    while (done < size && m_piece < m_pieces.size())
    {
        const RarPiece &piece = m_pieces[m_piece];
        const uint64_t left = piece.size - m_piece_position;
        if (left == 0)
        {
            m_piece++;
            m_piece_position = 0;
            continue;
        }
        const size_t chunk = (left < size - done) ? (size_t)left : size - done;
        ByteSource *part = m_parts.Part(piece.part);
        if (part == NULL || !part->Read(piece.offset + m_piece_position, static_cast<unsigned char *>(data) + done, chunk))
        {
            m_piece = m_pieces.size();
            break;
        }
        m_piece_position += chunk;
        done += chunk;
    }
    return done;
}

bool RarInput::Refill()
{
    m_buffered = ReadBytes(&m_buffer[0], m_buffer.size());
    m_position = 0;
    return m_buffered > 0;
}

unsigned char RarInput::MissingByte()
{
    m_missing_bytes++;
    return 0;
}
