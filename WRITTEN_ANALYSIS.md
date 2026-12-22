# Cache and Optimization Analysis

Name: Eytan Sheinfeld

## 1. Struct layout

Explain why `Tile` contains padding. Identify each padding region and explain why it exists.
For Byte 1, it is because values requires a multiple of 2 for the short.
For Bytes 50-51 it is because checksum needs a multiple of 4 for the int
Bytes 57-59 is to make the total size a multiple of four to maintain alignment of the tiles in the array, because 4 is the highest alignment requirement contained within from checksum.

## 2. Policy report

Run:

```bash
make policy-report
```

Paste the twelve result rows below.

```text
FIFO,write-through,write-allocate,21348,540,532,0,8064,452088
FIFO,write-through,no-write-allocate,21240,648,532,0,8064,457488
FIFO,write-back,write-allocate,21348,540,532,540,540,75888
FIFO,write-back,no-write-allocate,21240,648,532,540,648,86688
LRU,write-through,write-allocate,21348,540,532,0,8064,452088
LRU,write-through,no-write-allocate,21240,648,532,0,8064,457488
LRU,write-back,write-allocate,21348,540,532,540,540,75888
LRU,write-back,no-write-allocate,21240,648,532,540,648,86688
Random,write-through,write-allocate,21284,604,596,0,8064,455288
Random,write-through,no-write-allocate,21132,756,588,0,8064,462888
Random,write-back,write-allocate,21284,604,596,593,593,81738
Random,write-back,no-write-allocate,21132,756,588,587,747,97038
```

## 3. Replacement policy

Which replacement policy did you choose in `choose_cache_configuration`? Use your measured hits, misses, and evictions to explain why it was appropriate for this workload. If two policies tied, explain why the access pattern made their decisions equivalent.
LRU, because it tied with FIFO for misses and evictions. Since the program moves forward always, the first line in is also going to be the least recently used, hence the tie. Both had 21,348 hits, 540 misses, and 532 evictions. Meanwhile, random was sometimes throwing out lines we were still using, leading to fewer hits and more misses and evictions.

## 4. Write policy

Did write-through or write-back perform better? Explain the result using dirty bits, repeated writes, write backs, and lower-level writes.
Write back did much better. Each tile makes 14 stores, so for 576 tiles it would be 8064 stores which is a lot of repeated writes. Write through would send each of those stores down for lower-level writes, while write back  would set the dirty bit and write each line only one time on either the line's eviction or at the final flush for 540 write backs. Write through has 0 write backs, because it never has dirty lines

## 5. Store-miss policy

Did write-allocate or no-write-allocate perform better? Explain whether a line written on a miss was reused soon afterward.
Write allocate is the clear winner, given that it has 540 misses versus 648. Most of the stores are going to be cache hits given that the line was just read in. The only time that wouldn't happen would be if checksum or dirty started a new line that the next tile would then be reusing.

## 6. Program organization

Compare the supplied naive simulated workload with your optimized simulated workload. Explain how your order of accesses changed temporal and spatial locality.
For a 24x24 grid with LRU, write-back, and write-allocate, misses fell from 2628 to just 540. The naive simulated workload visits 24 rows before coming back to a tile, and the cache only holds 8 lines, so there were going to be lots of misses by necessity of the design. In the optimized version each tile is done at once so that you don't need to go back to it, leading to way fewer misses (better temporal locality). On the spatial side of things, neighboring tiles share lines and they are visited one after another. Our total accesses went down to 38 from 50 per tile because we aren't rereading values.

## 7. 2D traversal

Explain how the real C grid is laid out in memory. Compare the address jump made by moving to the next column with the address jump made by moving to the next row while keeping the same column.
The grid is done by row, so the next column will always be 60 bytes ahead, while the next row will be 64 times the 60 bytes, so 3840 bytes, or 60 cache lines.

## 8. Loop unrolling

What loop-control work is performed once per four values in your unrolled checksum but once per value in a normal scalar loop?
The loop-control work is the counter incrementing, the comparison and branch. There will be 3 rounds instead of 12 even though there are still 12 additions. Unrolling really just helps with the overhead, not the actual math.

## 9. SIMD

How many `short` lanes are processed by your 128-bit SSE2 operation? Why do the final four lanes need separate scalar handling?
128 / 16 = 8 lanes. 4 remain (in 8 bytes) so another 16 byte load would go over past the array

## 10. Final benchmark

Paste your result from:

```bash
make benchmark
```

```text
Naive median:     0.032167 seconds
Optimized median: 0.003302 seconds
Improvement:      89.7%
PASS: performance target reached
```

Explain which parts of the speedup come from better memory locality and which parts come from reducing instruction overhead or processing multiple values per instruction.
By going row by row and not three column passes, we get vastly better temporal and spatial locality while cutting down on the loop overhead and rereads. I would guess that SIMD and the unrolling did reduce instruction overhead in principle, but did not help speed up nearly as much as just fixing locality. The scale is simply that much more important in terms of cache.

## 11. Inlining tradeoff

Would inlining a tiny helper always improve the program? Explain the possible benefit and the possible instruction-cache/code-size cost discussed in lecture.
I would not say always. There would be no overhead from the call and return, but the cost of the larger code, which could cause instruction-cache misses. 
