// Reducers, accumulators and sort-family operations with data-driven axes on a fuzz-shaped
// xarray<double> (rank <= 4, dims 0..6): sum/mean/prod/amax/norm over an axis set, cumsum,
// sort/argsort/partition/argmax/unique, pad, histogram. Axes are reduced modulo the rank
// and made unique (the reducers' documented domain).
#include <algorithm>
#include <cstdint>
#include <exception>
#include <vector>

#include "fuzz_common.hpp"
#include "xtensor/containers/xarray.hpp"
#include "xtensor/core/xmath.hpp"
#include "xtensor/misc/xhistogram.hpp"
#include "xtensor/misc/xpad.hpp"
#include "xtensor/misc/xsort.hpp"
#include "xtensor/reducers/xaccumulator.hpp"
#include "xtensor/reducers/xnorm.hpp"
#include "xtensor/reducers/xreducer.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    fuzz::reader r{data, size};
    auto shape = r.shape(4, 6);
    const uint8_t op = r.u8();
    const uint8_t naxes = r.u8();
    std::vector<size_t> axes;
    const size_t dim = shape.size();
    for (size_t i = 0; i < naxes % 4; ++i)
    {
        const uint8_t b = r.u8();
        if (dim && std::find(axes.begin(), axes.end(), b % dim) == axes.end())
        {
            axes.push_back(b % dim);
        }
    }
    std::sort(axes.begin(), axes.end());
    const uint8_t p1 = r.u8();
    const uint8_t p2 = r.u8();
    xt::xarray<double> a = xt::xarray<double>::from_shape(shape);
    r.fill(a);
    try
    {
        switch (op % 10)
        {
            case 0:
            {
                xt::xarray<double> s = xt::sum(a, axes);
                xt::xarray<double> m = xt::mean(a, axes);
                fuzz::sink(s);
                fuzz::sink(m);
                break;
            }
            case 1:
            {
                xt::xarray<double> s = xt::prod(a, axes);
                xt::xarray<double> m = xt::amax(a, axes);
                fuzz::sink(s);
                fuzz::sink(m);
                break;
            }
            case 2:
            {
                xt::xarray<double> n = xt::norm_l2(a, axes, xt::evaluation_strategy::immediate);
                xt::xarray<double> n1 = xt::norm_l1(a, axes, xt::evaluation_strategy::immediate);
                fuzz::sink(n);
                fuzz::sink(n1);
                break;
            }
            case 3:
                if (dim)
                {
                    xt::xarray<double> c = xt::cumsum(a, p1 % dim);
                    xt::xarray<double> c2 = xt::cumprod(a);
                    fuzz::sink(c);
                    fuzz::sink(c2);
                }
                break;
            case 4:
                if (dim)
                {
                    xt::xarray<double> s = xt::sort(a, std::ptrdiff_t(p1 % dim));
                    auto as = xt::argsort(a, std::ptrdiff_t(p1 % dim));
                    xt::xarray<std::size_t> asi = as;
                    fuzz::sink(s);
                    fuzz::sink(asi);
                }
                break;
            case 5:
            {
                xt::xarray<double> flat = xt::flatten(a);
                if (flat.size())
                {
                    xt::xarray<double> p = xt::partition(flat, p1 % flat.size());
                    xt::xarray<std::size_t> ap = xt::argpartition(flat, p2 % flat.size());
                    fuzz::sink(p);
                    fuzz::sink(ap);
                }
                break;
            }
            case 6:
            {
                xt::xarray<double> u = xt::unique(a);
                fuzz::sink(u);
                if (dim && a.size())
                {
                    xt::xarray<std::size_t> am = xt::argmax(a, p1 % dim);
                    fuzz::sink(am);
                }
                break;
            }
            case 7:
            {
                std::vector<std::vector<size_t>> pw(dim);
                for (auto& w : pw)
                {
                    w = {size_t(r.u8() % 4), size_t(r.u8() % 4)};
                }
                static const xt::pad_mode modes[] = {
                    xt::pad_mode::constant,
                    xt::pad_mode::symmetric,
                    xt::pad_mode::reflect,
                    xt::pad_mode::wrap,
                    xt::pad_mode::periodic,
                    xt::pad_mode::edge};
                xt::xarray<double> p = xt::pad(a, pw, modes[p1 % 6], double(p2));
                fuzz::sink(p);
                break;
            }
            case 8:
            {
                xt::xarray<double> flat = xt::flatten(a);
                xt::xarray<double> h = xt::histogram(flat, std::size_t(p1 % 16) + 1);
                fuzz::sink(h);
                break;
            }
            default:
            {
                xt::xarray<double> med = xt::median(a);
                fuzz::sink(med);
                if (dim)
                {
                    xt::xarray<double> m2 = xt::median(a, std::ptrdiff_t(p1 % dim));
                    fuzz::sink(m2);
                }
                break;
            }
        }
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
