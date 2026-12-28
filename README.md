# VectorCore · exact cosine search in C++20

A header-only index for studying when parallel scans repay their scheduling overhead.

```sh
make test
make benchmark
```

```cpp
#include "index.hpp"
int main() {
    vectorcore::Index index(2);
    index.add(std::vector<float>{3,4});
    auto hits = index.search(std::vector<float>{1,0}, 10, 2);
    // Each pair holds cosine similarity and zero-based insertion ID.
}
```

## Design

The index caches normalized float rows contiguously. Each worker scans a disjoint range and keeps only its best k candidates in a heap. Any discarded candidate already has k better neighbors in its own range, so merging the retained hits preserves the global result. Equal scores favor smaller IDs. Finish all writes before concurrent reads.

For N rows of width D and P workers, storage is about 4ND bytes plus vector capacity. Search costs O(ND + N log(k+1) + Pk log(Pk+1)) total work and O(D + Pk) scratch space. Each query launches fresh tasks. Small indexes may favor a single worker.

## One CPU run

[Raw CSV](results.csv) · GCC 14.2 -O3 on a shared Linux runner · seed 42 · 50,000 × 128 Gaussian values · k=10. After five warmups, 50 identical queries per configuration gave median latencies of 2.73, 1.75 and 1.26 ms for one, two and four workers. Percentiles use nearest ranks. The ID checksum includes warmups. Unit tests independently check an analytical ranking, ties, empty indexes and invalid vectors.

This AI-assisted portfolio experiment uses exhaustive scanning and in-memory data. Hardware, compiler and thread scheduling affect timing. The benchmark excludes ingestion.

## Data flow

```mermaid
flowchart LR
  V[Vectors] --> U[Normalize once]
  U --> I[Contiguous storage]
  I --> A[Shard 1 heap]
  I --> B[Shard 2 heap]
  Q[Unit query] --> A
  Q --> B
  A --> M[Merge by score and ID]
  B --> M
  M --> K[Top k]
```
