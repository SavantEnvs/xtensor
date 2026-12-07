// Views with data-driven slices: xt::strided_view with an xstrided_slice_vector (integer index,
// range with signed start/stop/step, all, newaxis, ellipsis), xt::view with ranges, and
// xt::filter / index_view, over a fuzz-shaped xarray<int>. Each view is read into a new array,
// assigned through, and iterated. Steps of 0 are excluded (a range's precondition).
#include <cstdint>
#include <exception>
#include <vector>

#include "fuzz_common.hpp"
#include "xtensor/containers/xarray.hpp"
#include "xtensor/views/xindex_view.hpp"
#include "xtensor/views/xslice.hpp"
#include "xtensor/views/xstrided_view.hpp"
#include "xtensor/views/xview.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    fuzz::reader r{data, size};
    auto shape = r.shape(4, 6);
    const uint8_t op = r.u8();
    const size_t nslices = r.u8() % 6;
    // An integer index must lie in [0, shape[axis]) for the axis it selects: strided_view does not
    // bounds-check integer indices (numpy raises IndexError; xtensor leaves it to the caller), so
    // the harness reduces it modulo that axis' length. Ranges are clamped by xtensor itself.
    // After an ellipsis the selected axis is not known here, so integer indices become all().
    xt::xstrided_slice_vector sv;
    bool used_ellipsis = false;
    size_t axis = 0;
    for (size_t i = 0; i < nslices; ++i)
    {
        const uint8_t kind = r.u8();
        const int start = r.s8() % 8;
        const int stop = r.s8() % 8;
        int step = r.s8() % 4;
        if (step == 0)
        {
            step = 1;
        }
        switch (kind % 6)
        {
            case 0:
                if (!used_ellipsis && axis < shape.size() && shape[axis] > 0)
                {
                    sv.push_back(static_cast<std::ptrdiff_t>(static_cast<size_t>(start + 8) % shape[axis]));
                }
                else
                {
                    sv.push_back(xt::all());
                }
                ++axis;
                break;
            case 1: sv.push_back(xt::range(start, stop, step)); ++axis; break;
            case 2: sv.push_back(xt::range(start, stop)); ++axis; break;
            case 3: sv.push_back(xt::all()); ++axis; break;
            case 4: sv.push_back(xt::newaxis()); break;
            default:
                if (!used_ellipsis)
                {
                    sv.push_back(xt::ellipsis());
                    used_ellipsis = true;
                }
                break;
        }
    }
    const int fillv = r.s8();
    xt::xarray<int> a = xt::xarray<int>::from_shape(shape);
    r.fill(a);
    try
    {
        switch (op % 4)
        {
            case 0:
            case 1:
            {
                auto v = xt::strided_view(a, sv);
                xt::xarray<int> copy = v;
                fuzz::sink(copy);
                if (op & 4)
                {
                    v = fillv;
                }
                fuzz::sink(v);
                fuzz::sink(a);
                break;
            }
            case 2:
                if (a.dimension() >= 1)
                {
                    const int st = r.s8() % 8, sp = r.s8() % 8;
                    int step = r.s8() % 4;
                    if (step == 0)
                    {
                        step = -1;
                    }
                    auto v = xt::view(a, xt::range(st, sp, step));
                    xt::xarray<int> copy = v;
                    fuzz::sink(copy);
                    v += fillv;
                    fuzz::sink(a);
                }
                break;
            default:
            {
                auto f = xt::filter(a, a > fillv);
                xt::xarray<int> copy = f;
                fuzz::sink(copy);
                f = 0;
                fuzz::sink(a);
                break;
            }
        }
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
