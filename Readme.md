# High-Performance Policy-Based Hash Map (HFT-Grade)

A ultra-low latency C++ template library providing a customizable Hash Map designed to outperform `std::unordered_map` by leveraging flat memory layouts, policy-based design, and cache-aware architectures.

## 🚀 Performance Objective
The primary goal is to minimize **L1/L2 cache misses** and eliminate **pointer chasing**. By using open-addressing and contiguous memory, this implementation aims for a **2x-5x speedup** over node-based standard library implementations.

---

## 🛠 Features & Requirements

### 1. Policy-Based Architecture
The map uses compile-time policies to allow zero-overhead customization:
* **Collision Strategy:** Switch between **Linear/Quadratic Probing** (Open Addressing) and **Separate Chaining**.
* **Custom Buckets:** For Chaining, the user can specify the underlying container (e.g., `std::vector`, `std::list`, or a custom fixed-size array).
* **Probing Logic:** Provide a custom function object to define how the next slot is found.
* **Hashing:** Pluggable hash functions (e.g., MurmurHash3, MeowHash, or `std::hash`).

### 2. HFT Optimizations
* **Power-of-Two Sizing:** Table sizes are constrained to $2^n$ to replace `operator%` with bitwise `& (size - 1)`.
* **Cache Alignment:** Optional padding to ensure entries align with 64-byte cache lines to prevent **False Sharing**.
* **O(1) Size Method:** A dedicated counter ensures size queries do not iterate.
* **Flat Layout:** In Probing mode, keys and values are stored in a contiguous buffer to maximize spatial locality.



---

## 📊 Benchmarking & Dataset

### The Challenge: NASDAQ ITCH Data Aggregation
To simulate a real-world connectivity team task, the map is tested by aggregating volume from market data feeds.
* **Dataset:** 10M+ records of `[Ticker Symbol, Price, Volume]`.
* **Task:** Count unique symbols and sum their total traded volume.
* **Key Constraints:** * Symbols are 1-8 characters (optimized for SSO).
    * High-contention updates for "hot" tickers (e.g., AAPL, TSLA).

### Target Metrics
| Metric | Target |
| :--- | :--- |
| **Avg Lookup Latency** | < 20 ns |
| **Tail Latency (P99)** | < 100 ns |
| **Load Factor** | Configurable (Default 0.7 for Probing) |

---

## 🏗 Implementation Details

### Class Signature Example
```cpp
template <
    typename Key,
    typename Value,
    typename Hash = std::hash<Key>,
    typename CollisionPolicy = LinearProbingPolicy,
    typename BucketContainerFactory = VectorProvider // For Chaining
>
class HftHashMap;