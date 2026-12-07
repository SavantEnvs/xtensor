// CSV reader: xt::load_csv<T>(std::istream&, delimiter, skip_rows, max_rows, comments).
// The first 4 bytes choose the element type, delimiter, skip_rows and max_rows; the rest
// is the CSV text. The loaded tensor is written back with dump_csv.
#include <cstdint>
#include <exception>
#include <sstream>
#include <string>

#include "xtensor/io/xcsv.hpp"

template <class T>
static void run(const std::string& text, char delim, size_t skip, std::ptrdiff_t max_rows)
{
    std::istringstream in(text);
    try
    {
        auto t = xt::load_csv<T>(in, delim, skip, max_rows, "#");
        std::ostringstream out;
        xt::dump_csv(out, t);
        volatile size_t n = out.str().size();
        (void) n;
    }
    catch (const std::exception&)
    {
    }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 4)
    {
        return -1;
    }
    static const char delims[] = {',', ';', '\t', ' ', '|', ':', 'a', '\0'};
    const uint8_t sel = data[0];
    const char delim = delims[data[1] % sizeof(delims)];
    const size_t skip = data[2] % 4;
    const std::ptrdiff_t max_rows = static_cast<std::ptrdiff_t>(data[3] % 8) - 1;  // -1 = all rows
    std::string text(reinterpret_cast<const char*>(data + 4), size - 4);
    switch (sel % 4)
    {
        case 0: run<double>(text, delim, skip, max_rows); break;
        case 1: run<int>(text, delim, skip, max_rows); break;
        case 2: run<float>(text, delim, skip, max_rows); break;
        default: run<std::string>(text, delim, skip, max_rows); break;
    }
    return 0;
}
