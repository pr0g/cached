# cached

A series of utilities and small demos to demonstrate various cache and virtual memory effects.

This work was heavily inspired by the excellent paper, [_What Every Programmer Should Know About Memory_](https://people.freebsd.org/~lstewart/articles/cpumemory.pdf) by Ulrich Drepper.

## cache-demo-1

This demo allows you to specify the spacing (`--spacing`) between allocations. The demo allocates as many items of that size that will fit in the available working set, which grows from 2^10 (1024) bytes to 2^30 (1,073,741,824) bytes. The main point is to show how performance degrades in the sequential iteration case as the spacing increases (this can be switched with `--traversal`, to set either `sequential` or `random`). The smaller sizes highlight how effective the prefetcher is.

## cache-demo-2

This demo allows you to specify the page size (`--page-size`) (likely either 4096 bytes, or 16384 bytes on an M-Series Mac) and the count (`--count`), which should for the purposes of this test be twice the associativity of the cache of the machine. The test shows how when the number of elements exceeds the associativity, with each element being added to the same cache set, performance drops as soon as cache lines start needing to be evicted again to make space for new elements.

## cache-demo-3

This demo is inspired by Figure 3.12 in _What Every Programmer Should Know About Memory_. It attempts to reproduce the same results for a modern CPU. The node size (`--node-size`) determines the spacing of the elements (it's best to use the cache-line size of the target CPU), the cache line size (`--cache-line-size`) can also be set, and then the page size (`--page-size`). The demo allocates a node on a new page for every allocation (and reserves a large amount of virtual memory to make this possible). By setting the cache line size, this ensures each page allocation doesn't end up in the same cache set. An offset into each page will be used, which wraps around when the set size is exceeded to ensure an even distribution of cache lines are used.

## cache-demo-4

This demo is a canonical example of false sharing. You can specify `--threads` to set the number of threads used, `--spacing` to adjust the gap/offset between each counter (used per thread), `--increments` sets the total number of increments to be performed, and `--repeats` allows you to control how many times to run the demo/experiment at a time (the fastest time is then returned in the output). Notice the difference in performance when setting spacing to either 64 or 128 (depending on the cache line size of the platform) to adjust the space between the counters. When counters are on their own cache line, false sharing is avoided.
