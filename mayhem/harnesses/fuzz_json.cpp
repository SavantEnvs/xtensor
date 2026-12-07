// JSON deserializer: nlohmann::json::parse of the fuzz bytes, then xt::from_json into an
// xarray<double>, a fixed-rank xtensor<double,2> and a view of a fixed array, and to_json back.
#include <cstdint>
#include <exception>
#include <string>

#include <nlohmann/json.hpp>

#include "xtensor/containers/xarray.hpp"
#include "xtensor/containers/xtensor.hpp"
#include "xtensor/io/xjson.hpp"
#include "xtensor/views/xview.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    nlohmann::json j = nlohmann::json::parse(data, data + size, nullptr, false);
    if (j.is_discarded())
    {
        return -1;
    }
    try
    {
        xt::xarray<double> a = j.get<xt::xarray<double>>();
        nlohmann::json back;
        xt::to_json(back, a);
        volatile size_t n = back.dump().size();
        (void) n;
    }
    catch (const std::exception&)
    {
    }
    try
    {
        xt::xtensor<double, 2> t;
        xt::from_json(j, t);
        volatile size_t n = t.size();
        (void) n;
    }
    catch (const std::exception&)
    {
    }
    try
    {
        xt::xarray<double> base = xt::xarray<double>::from_shape({3, 4});
        base.fill(0.0);
        auto v = xt::view(base, 1, xt::all());
        xt::from_json(j, v);
        volatile double s = base(1, 0);
        (void) s;
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
