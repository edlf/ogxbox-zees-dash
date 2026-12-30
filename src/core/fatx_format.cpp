#include "fatx_format.h"

static const uint32_t HEADER_BYTES = 4096;
static const uint32_t FAT_CHUNK_BYTES = 64 * 1024;
static const uint32_t FAT_MEDIA = 0xFFFFFFF8; // Entry 0
static const uint32_t FAT_CHAIN_END = 0xFFFFFFFF;
static const uint32_t ROOT_CLUSTER = 1;
static const uint32_t SMALLEST_CLUSTER = 16 * 1024;
static const uint64_t SMALLEST_CLUSTER_VOLUME = 256ull * 1024 * 1024 * 1024;
static const char NO_MORE_FILES = (char)0xFF;

// A FAT entry has 2 bytes on small volumes
struct FatLayout
{
    uint32_t entry_bytes;
    uint64_t fat_bytes;
};

static FatLayout layout_for(const FatxVolume &volume)
{
    const uint32_t largest_short_fat = 0xFFF0;
    const uint64_t entries = volume.bytes / FatxClusterBytes(volume) + 1;
    FatLayout layout;
    layout.entry_bytes = (entries < largest_short_fat) ? 2 : 4;
    layout.fat_bytes = (entries * layout.entry_bytes + HEADER_BYTES - 1) / HEADER_BYTES * HEADER_BYTES;
    return layout;
}

static void put_number(std::string &data, size_t offset, uint32_t value, uint32_t bytes)
{
    for (uint32_t i = 0; i < bytes; i++)
    {
        data[offset + i] = (char)(value >> (8 * i));
    }
}

static bool write_fat(FatxTarget &target, const FatLayout &layout)
{
    const int percent_of_all = 95;
    std::string chunk(FAT_CHUNK_BYTES, '\0');
    put_number(chunk, 0, FAT_MEDIA, layout.entry_bytes);
    put_number(chunk, ROOT_CLUSTER * layout.entry_bytes, FAT_CHAIN_END, layout.entry_bytes);
    uint64_t written = 0;
    while (written < layout.fat_bytes)
    {
        const uint64_t left = layout.fat_bytes - written;
        const size_t size = (left < chunk.size()) ? (size_t)left : chunk.size();
        if (!target.Write(HEADER_BYTES + written, &chunk[0], size))
        {
            return false;
        }
        if (written == 0)
        {
            chunk.assign(chunk.size(), '\0');
        }
        written += size;
        target.SetPercent((int)(written * percent_of_all / layout.fat_bytes));
    }
    return true;
}

// A memory unit's clusters are counted in sectors of 4 KB
static std::string make_header(const FatxVolume &volume, uint32_t serial)
{
    const uint32_t sector_bytes = volume.is_memory_unit ? 4096 : 512;
    std::string header(HEADER_BYTES, NO_MORE_FILES);
    header.replace(0, 4, "FATX");
    put_number(header, 4, serial, 4);
    put_number(header, 8, FatxClusterBytes(volume) / sector_bytes, 4);
    put_number(header, 12, ROOT_CLUSTER, 4);
    put_number(header, 16, 0, 2);
    return header;
}

uint32_t FatxClusterBytes(const FatxVolume &volume)
{
    uint32_t cluster = SMALLEST_CLUSTER;
    uint64_t largest_volume = SMALLEST_CLUSTER_VOLUME;
    while (!volume.is_memory_unit && volume.bytes > largest_volume)
    {
        cluster *= 2;
        largest_volume *= 2;
    }
    return cluster;
}

bool FormatFatx(FatxTarget &target, const FatxVolume &volume, uint32_t serial)
{
    const FatLayout layout = layout_for(volume);
    const uint64_t root_offset = HEADER_BYTES + layout.fat_bytes;
    const std::string no_header(HEADER_BYTES, NO_MORE_FILES);
    const std::string empty_root(FatxClusterBytes(volume), NO_MORE_FILES);
    if (volume.bytes < root_offset + empty_root.size())
    {
        return false;
    }
    const std::string header = make_header(volume, serial);
    const bool formatted = target.Write(0, &no_header[0], no_header.size()) && write_fat(target, layout) &&
                           target.Write(root_offset, &empty_root[0], empty_root.size()) && target.Write(0, &header[0], header.size());
    target.SetPercent(100);
    return formatted;
}
