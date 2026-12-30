#ifndef RAR_FILTERS_H_
#define RAR_FILTERS_H_

#include <stddef.h>
#include <stdint.h>
#include <vector>

// What rar did to a block of a file before packing it, so it gets smaller
enum RarFilterKind
{
    RAR_FILTER_DELTA,
    RAR_FILTER_X86_CALLS,
    RAR_FILTER_X86_CALLS_AND_JUMPS,
    RAR_FILTER_ARM_CALLS,
    RAR_FILTER_ITANIUM_CALLS,
    RAR_FILTER_PICTURE,
    RAR_FILTER_SOUND
};

struct RarFilter
{
    RarFilterKind kind;
    uint32_t start; // See RarWindow::Unpacked()
    uint32_t length;
    uint32_t channels;
    uint32_t row_length; // Of a picture
    uint32_t red_offset;
};

// Undoes it. file_offset is where the block is in its file.
void UndoRarFilter(const RarFilter &filter, uint32_t file_offset, std::vector<unsigned char> &block);

#endif // RAR_FILTERS_H_
