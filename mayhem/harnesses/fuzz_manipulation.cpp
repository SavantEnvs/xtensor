// Array manipulation API (misc/xmanipulation.hpp) on a fuzz-shaped xarray<int>: roll, flip,
// rot90, transpose, swapaxes, moveaxis, squeeze, expand_dims, split, repeat, atleast_Nd,
// trim_zeros. Shape (rank <= 4, dims 0..6, zero-length allowed), operation, axes and shift
// come from the input; axes are reduced modulo the rank (the functions' documented domain).
#include <cstdint>
#include <exception>
#include <numeric>
#include <vector>

#include "fuzz_common.hpp"
#include "xtensor/containers/xarray.hpp"
#include "xtensor/containers/xtensor.hpp"
#include "xtensor/misc/xmanipulation.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    fuzz::reader r{data, size};
    auto shape = r.shape(4, 6);
    const uint8_t op = r.u8();
    const std::ptrdiff_t shift = r.s8();
    const uint8_t b1 = r.u8();
    const uint8_t b2 = r.u8();
    const uint8_t b3 = r.u8();
    xt::xarray<int> a = xt::xarray<int>::from_shape(shape);
    r.fill(a);
    const size_t dim = a.dimension();
    try
    {
        switch (op % 14)
        {
            case 0:
            {
                xt::xarray<int> b = xt::roll(a, shift);
                fuzz::sink(b);
                break;
            }
            case 1:
                if (dim)
                {
                    xt::xarray<int> b = xt::roll(a, shift, static_cast<std::ptrdiff_t>(b1 % dim));
                    fuzz::sink(b);
                }
                break;
            case 2:
                if (dim)
                {
                    xt::xarray<int> b = xt::flip(a, b1 % dim);
                    fuzz::sink(b);
                }
                break;
            case 3:
                if (dim >= 2 && b1 % dim != b2 % dim)
                {
                    std::array<std::ptrdiff_t, 2> axes = {std::ptrdiff_t(b1 % dim), std::ptrdiff_t(b2 % dim)};
                    xt::xarray<int> b;
                    switch (b3 % 4)
                    {
                        case 0: b = xt::rot90<0>(a, axes); break;
                        case 1: b = xt::rot90<1>(a, axes); break;
                        case 2: b = xt::rot90<2>(a, axes); break;
                        default: b = xt::rot90<-1>(a, axes); break;
                    }
                    fuzz::sink(b);
                }
                break;
            case 4:
            {
                std::vector<size_t> perm(dim);
                std::iota(perm.begin(), perm.end(), size_t(0));
                for (size_t i = dim; i > 1; --i)
                {
                    std::swap(perm[i - 1], perm[r.u8() % i]);
                }
                xt::xarray<int> b = xt::transpose(a, perm, xt::check_policy::full());
                xt::xarray<int> c = xt::transpose(a);
                fuzz::sink(b);
                fuzz::sink(c);
                break;
            }
            case 5:
                if (dim)
                {
                    xt::xarray<int> b = xt::swapaxes(a, std::ptrdiff_t(b1 % dim), std::ptrdiff_t(b2 % dim));
                    fuzz::sink(b);
                }
                break;
            case 6:
                if (dim)
                {
                    xt::xarray<int> b = xt::moveaxis(a, std::ptrdiff_t(b1 % dim), std::ptrdiff_t(b2 % dim));
                    fuzz::sink(b);
                }
                break;
            case 7:
            {
                xt::xarray<int> b = xt::squeeze(a);
                fuzz::sink(b);
                if (dim)
                {
                    std::vector<size_t> ax = {b1 % dim};
                    xt::xarray<int> c = xt::squeeze(a, ax, xt::check_policy::full());
                    fuzz::sink(c);
                }
                break;
            }
            case 8:
            {
                xt::xarray<int> b = xt::expand_dims(a, b1 % (dim + 1));
                fuzz::sink(b);
                break;
            }
            case 9:
                if (dim)
                {
                    auto parts = xt::split(a, size_t(b1 % 7) + 1, b2 % dim);
                    for (auto& p : parts)
                    {
                        xt::xarray<int> e = p;
                        fuzz::sink(e);
                    }
                }
                break;
            case 10:
                if (dim)
                {
                    const size_t axis = b1 % dim;
                    if (b2 & 1)
                    {
                        std::vector<size_t> reps(a.shape()[axis]);
                        for (auto& x : reps)
                        {
                            x = r.u8() % 4;
                        }
                        xt::xarray<int> b = xt::repeat(a, reps, axis);
                        fuzz::sink(b);
                    }
                    else
                    {
                        xt::xarray<int> b = xt::repeat(a, size_t(b3 % 5), axis);
                        fuzz::sink(b);
                    }
                }
                break;
            case 11:
            {
                xt::xarray<int> b = xt::atleast_3d(a);
                xt::xarray<int> c = xt::atleast_Nd<5>(a);
                xt::xarray<int> d = xt::ravel(a);
                fuzz::sink(b);
                fuzz::sink(c);
                fuzz::sink(d);
                break;
            }
            case 12:
            {
                xt::xarray<int> flat = xt::flatten(a);
                static const char* dirs[] = {"f", "b", "fb"};
                xt::xarray<int> b = xt::trim_zeros(flat, dirs[b1 % 3]);
                fuzz::sink(b);
                break;
            }
            default:
            {
                // chained: roll the result of a transpose (strided, non-contiguous input)
                xt::xarray<int> t = xt::transpose(a);
                xt::xarray<int> b = xt::roll(t, shift);
                fuzz::sink(b);
                break;
            }
        }
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
