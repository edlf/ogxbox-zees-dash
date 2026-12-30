#ifndef RAR3_DECODER_H_
#define RAR3_DECODER_H_

#include "ppmd_model.h"
#include "rar_decoder.h"

// What WinRAR 3 and 4 pack with: matches, or PPMd for text. Its filters are
// programs, but WinRAR only ever wrote a few, which are known by their checksum.
class Rar3Decoder : public RarDecoder
{
  public:
    // How much PPMd may use
    explicit Rar3Decoder(size_t memory_max);
    RarResult Decode(RarInput &input, RarWindow &window);

  private:
    static const unsigned int ALL_CODES = 404;

    // A filter program and the last length it was used with
    struct Program
    {
        RarFilterKind kind;
        uint32_t length;
    };

    enum Step
    {
        STEP_NEXT,
        STEP_END_OF_FILE,
        STEP_DAMAGED
    };

    Step ReadTables(RarInput &input);
    Step StartText(RarInput &input);
    Step DecodeMatches(RarInput &input, RarWindow &window);
    Step DecodeText(RarInput &input, RarWindow &window);
    Step EndBlock(RarInput &input);
    void DecodeMatch(unsigned int code, RarInput &input, RarWindow &window);
    uint32_t ReadDistance(RarInput &input);
    void RepeatMatch(unsigned int code, RarInput &input, RarWindow &window);
    unsigned int ReadPackedByte(RarInput &input);
    bool ReadFilter(RarInput &input, RarWindow &window);
    bool AddFilter(unsigned int flags, const std::vector<unsigned char> &definition, RarWindow &window);

    HuffmanTable m_main;
    HuffmanTable m_distances;
    HuffmanTable m_low_distances;
    HuffmanTable m_repeat_lengths;
    unsigned char m_lengths[ALL_CODES];
    bool m_has_tables;
    RecentDistances m_recent;
    uint32_t m_last_length;
    uint32_t m_last_low_distance;
    unsigned int m_low_distance_repeats;

    size_t m_memory_max;
    PpmdModel m_model;
    bool m_is_text;
    int m_escape;

    std::vector<Program> m_programs;
    size_t m_last_program;
};

#endif // RAR3_DECODER_H_
