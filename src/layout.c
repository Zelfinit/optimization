#include "cache_project.h"

/*
 * Tile layout under the x86-64 alignment rules:
 *
 *   offset  0       type       (char, 1 byte)
 *   offset  1       padding    (values must start at a multiple of 2)
 *   offsets 2-25    values     (12 shorts, 24 bytes)
 *   offsets 26-49   deltas     (12 shorts, 24 bytes)
 *   offsets 50-51   padding    (checksum must start at a multiple of 4)
 *   offsets 52-55   checksum   (int, 4 bytes)
 *   offset  56      dirty      (char, 1 byte)
 *   offsets 57-59   padding    (total size must be a multiple of 4)
 */

int tile_size_bytes(void) {
    return (int)sizeof(Tile);
}

int tile_type_offset(void) {
    return 0;
}

int tile_values_offset(void) {
    return 2;
}

int tile_deltas_offset(void) {
    return tile_values_offset() + TILE_LANES * (int)sizeof(short);
}

int tile_checksum_offset(void) {
    /* deltas ends at offset 50; round up to the next multiple of 4. */
    return 52;
}

int tile_dirty_offset(void) {
    return tile_checksum_offset() + (int)sizeof(int);
}

long tile_byte_offset(int row, int column, int columns) {
    /* Row-major order: skip the complete earlier rows, then earlier columns. */
    long flat_index = (long)row * columns + column;
    return flat_index * tile_size_bytes();
}

long value_byte_offset(int row, int column, int lane, int columns) {
    return tile_byte_offset(row, column, columns) +
           tile_values_offset() + lane * (long)sizeof(short);
}

long delta_byte_offset(int row, int column, int lane, int columns) {
    return tile_byte_offset(row, column, columns) +
           tile_deltas_offset() + lane * (long)sizeof(short);
}

long checksum_byte_offset(int row, int column, int columns) {
    return tile_byte_offset(row, column, columns) + tile_checksum_offset();
}

long dirty_byte_offset(int row, int column, int columns) {
    return tile_byte_offset(row, column, columns) + tile_dirty_offset();
}
