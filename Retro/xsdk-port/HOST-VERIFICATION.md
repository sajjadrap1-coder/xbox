# Host verification — 2026-12-07

Executed the eDRAM allocator regression on a Linux cloud host with:
```sh
g++ -std=c++11 -O2 -Wall -Wextra -Werror -fsanitize=undefined edram_layout_test.cpp -o edram_test
./edram_test
```

Actual output:
```
PASS: 100000 allocation/release operations; 8542 allocations, 41436 capacity rejections; no overlap
```

This tests the allocator's integer tile ranges, not Xbox GPU rendering. The native backend must query xsdk_gpu_target_tiles(width,height), wait for GPU completion before recycling a slot, and restore state after a resolve. The example tile counts in the test are illustrative. No XEX is produced by this host regression.

The GitHub Actions run 47871376611 has passed the V3 source verification job. As checked at approximately 17:04 UTC, its toolchain build was still in progress; the running job log archive was unavailable (HTTP 404). No PPSSPP executable has been produced.
