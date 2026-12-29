#pragma once
#include <cstddef>
#include <cstdint>

// Container format for .pak asset archives.
// asset_pak.cpp and the packer tool (tools/pak_tool.cpp).
//
// All integers are stored little-endian:
//
//   Offset  Size  Field
//   0       4     Magic, "RGP1"
//   4       4     Format version (VERSION)
//   8       4     Entry count
//   12      ...   Entry table, repeated `entry count` times:
//                     4   Name length in bytes
//                     N   Name (no null terminator)
//                     8   Data offset, absolute from the start of the file
//                     8   Data size in bytes
//   ...     ...   Data section: concatenated file bytes, in table order

namespace rgp::pak {
    inline constexpr char     MAGIC[4]     = {'R', 'G', 'P', '1'};
    inline constexpr uint32_t VERSION      = 1;
    inline constexpr size_t   HEADER_SIZE  = 12;
}
