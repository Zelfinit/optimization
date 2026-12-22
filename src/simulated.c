#include "cache_project.h"

void process_grid_optimized_simulated(Tile *grid,
                                      int rows,
                                      int columns,
                                      Cache *cache) {
    int row;
    int column;
    int lane;

    for (row = 0; row < rows; row++) {
        for (column = 0; column < columns; column++) {
            Tile *tile = &grid[row * columns + column];
            int sum = 0;

            for (lane = 0; lane < TILE_LANES; lane++) {
                int value_address =
                    (int)value_byte_offset(row, column, lane, columns);
                int delta_address =
                    (int)delta_byte_offset(row, column, lane, columns);
                short value;
                short delta;

                cache_access(cache, value_address, 0);
                value = tile->values[lane];

                cache_access(cache, delta_address, 0);
                delta = tile->deltas[lane];

                value = (short)(value + delta);
                cache_access(cache, value_address, 1);
                tile->values[lane] = value;

                sum += value;
            }

            cache_access(cache,
                         (int)checksum_byte_offset(row, column, columns),
                         1);
            tile->checksum = sum;

            cache_access(cache,
                         (int)dirty_byte_offset(row, column, columns),
                         1);
            tile->dirty = 1;
        }
    }
}

CacheChoice choose_cache_configuration(void) {
    CacheChoice choice;

    choice.replacement_policy = REPLACEMENT_LRU;
    choice.write_policy = WRITE_BACK;
    choice.allocation_policy = WRITE_ALLOCATE;
    return choice;
}
