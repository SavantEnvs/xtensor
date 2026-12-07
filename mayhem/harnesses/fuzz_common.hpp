// Shared helpers for the xtensor API harnesses: decode small shapes, selectors and
// signed arguments from the fuzz input, deterministically (no state across inputs).
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace fuzz
{
    struct reader
    {
        const uint8_t* data;
        size_t size;
        size_t pos = 0;

        uint8_t u8() { return pos < size ? data[pos++] : 0; }
        int8_t s8() { return static_cast<int8_t>(u8()); }
        bool empty() const { return pos >= size; }

        // rank in [0, max_rank], each dim in [0, max_dim] (zero-length dims allowed on purpose)
        std::vector<size_t> shape(size_t max_rank, size_t max_dim)
        {
            size_t rank = u8() % (max_rank + 1);
            std::vector<size_t> s(rank);
            for (auto& d : s)
            {
                d = u8() % (max_dim + 1);
            }
            return s;
        }

        template <class C>
        void fill(C& c)
        {
            for (auto& v : c)
            {
                v = static_cast<typename C::value_type>(s8());
            }
        }
    };

    template <class C>
    void sink(const C& c)
    {
        volatile double acc = 0;
        for (const auto& v : c)
        {
            acc = acc + static_cast<double>(v);
        }
        (void) acc;
    }
}
