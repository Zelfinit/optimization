#include "cache_project.h"

long process_grid_locality(Tile grid[][GRID_COLS], int rows) {
    long total = 0;
    int row;
    int column;
    int lane;

    for (row = 0; row < rows; row++) {
        for (column = 0; column < GRID_COLS; column++) {
            Tile *tile = &grid[row][column];
            int sum = 0;

            for (lane = 0; lane < TILE_LANES; lane++) {
                short value = (short)(tile->values[lane] + tile->deltas[lane]);
                tile->values[lane] = value;
                sum += value;
            }

            tile->checksum = sum;
            tile->dirty = 1;
            total += sum;
        }
    }

    return total;
}

int sum_values_unrolled(const short values[TILE_LANES]) {
    int sum = 0;
    int i;

    for (i = 0; i < TILE_LANES; i += 4) {
        sum += values[i];
        sum += values[i + 1];
        sum += values[i + 2];
        sum += values[i + 3];
    }

    return sum;
}

void add_values_simd(short values[TILE_LANES],
                     const short deltas[TILE_LANES]) {
    __m128i value_lanes = _mm_loadu_si128((const __m128i *)values);
    __m128i delta_lanes = _mm_loadu_si128((const __m128i *)deltas);
    int lane;

    _mm_storeu_si128((__m128i *)values,
                     _mm_add_epi16(value_lanes, delta_lanes));

    for (lane = 8; lane < TILE_LANES; lane++) {
        values[lane] = (short)(values[lane] + deltas[lane]);
    }
}

long process_grid_optimized(Tile grid[][GRID_COLS], int rows) {
    long total = 0;
    int row;
    int column;

    for (row = 0; row < rows; row++) {
        for (column = 0; column < GRID_COLS; column++) {
            Tile *tile = &grid[row][column];
            int sum;

            add_values_simd(tile->values, tile->deltas);
            sum = sum_values_unrolled(tile->values);

            tile->checksum = sum;
            tile->dirty = 1;
            total += sum;
        }
    }

    return total;
}
