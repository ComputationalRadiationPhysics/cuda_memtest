#include "../memtest_random.h"
#include <set>
int main()
{
    auto a = make_memtest_rng(12345678901234567ULL, 3);
    auto b = make_memtest_rng(12345678901234567ULL, 3);
    auto c = make_memtest_rng(12345678901234567ULL, 4);
    std::set<uint64_t> values;
    bool different = false;
    for (int i=0; i<4096; ++i) {
        auto v = a();
        if (v != b()) return 1;
        different |= v != c();
        values.insert(v);
    }
    return different && values.size() > 4000 ? 0 : 2;
}
