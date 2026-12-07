// Container assignment, broadcasting and reshape (containers/xcontainer.hpp, core/xassign.hpp):
// two fuzz-shaped xarray<double> operands (rank <= 5, dims 0..5) are assigned into fixed-rank
// xtensor<double,N> containers, combined with broadcasting arithmetic, broadcast to a shape,
// reshaped and resized. Mismatches must surface as exceptions, never as memory errors.
#include <cstdint>
#include <exception>
#include <vector>

#include "fuzz_common.hpp"
#include "xtensor/containers/xarray.hpp"
#include "xtensor/containers/xtensor.hpp"
#include "xtensor/core/xmath.hpp"
#include "xtensor/core/xoperation.hpp"
#include "xtensor/views/xbroadcast.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    fuzz::reader r{data, size};
    auto s1 = r.shape(5, 5);
    auto s2 = r.shape(5, 5);
    const uint8_t op = r.u8();
    xt::xarray<double> a = xt::xarray<double>::from_shape(s1);
    xt::xarray<double> b = xt::xarray<double>::from_shape(s2);
    r.fill(a);
    r.fill(b);
    try
    {
        switch (op % 8)
        {
            case 0:
            {
                xt::xtensor<double, 2> t;
                t = a;
                fuzz::sink(t);
                break;
            }
            case 1:
            {
                xt::xtensor<double, 3> t = xt::xtensor<double, 3>::from_shape({1, 1, 1});
                t = a + b;
                fuzz::sink(t);
                break;
            }
            case 2:
            {
                xt::xarray<double> c = a * b - a;
                fuzz::sink(c);
                break;
            }
            case 3:
            {
                auto bc = xt::broadcast(a, s2);
                xt::xarray<double> c = bc;
                fuzz::sink(c);
                break;
            }
            case 4:
            {
                a.reshape(s2);
                fuzz::sink(a);
                break;
            }
            case 5:
            {
                a.resize(s2);
                a += b;
                fuzz::sink(a);
                break;
            }
            case 6:
            {
                xt::xtensor<double, 1> t = xt::xtensor<double, 1>::from_shape({3});
                t.fill(1.0);
                t += a;
                xt::xarray<double> c = t;
                fuzz::sink(c);
                break;
            }
            default:
            {
                xt::xtensor<double, 2> t = xt::xtensor<double, 2>::from_shape({2, 2});
                t.fill(2.0);
                t = t * a;
                fuzz::sink(t);
                break;
            }
        }
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
