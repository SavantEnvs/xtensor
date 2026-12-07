// NPY reader: xt::load_npy<T>(std::istream&) on the raw fuzz bytes (magic, version,
// header dict, dtype/shape parsing, data read), for several element types since the
// dtype check rejects a mismatched T. Loaded arrays are re-serialised with dump_npy.
#include <cstdint>
#include <exception>
#include <sstream>
#include <string>

#include "xtensor/containers/xarray.hpp"
#include "xtensor/io/xnpy.hpp"

template <class T>
static void try_load(const std::string& bytes)
{
    std::istringstream in(bytes);
    try
    {
        auto a = xt::load_npy<T>(in);
        std::string out = xt::dump_npy(a);
        volatile size_t n = out.size();
        (void) n;
    }
    catch (const std::exception&)
    {
    }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::string bytes(reinterpret_cast<const char*>(data), size);
    try_load<double>(bytes);
    try_load<float>(bytes);
    try_load<int32_t>(bytes);
    try_load<int64_t>(bytes);
    try_load<uint8_t>(bytes);
    try_load<bool>(bytes);
    return 0;
}
