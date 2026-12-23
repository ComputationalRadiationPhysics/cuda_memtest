#include "../memtest_cli.h"
#include <initializer_list>
int main()
{
    unsigned n=7;
    if (!parse_unsigned("0",n) || n != 0) return 1;
    for (auto text : {"-1","xyz","1x","", "4294967296","+1"," 1"})
        if (parse_unsigned(text,n)) return 2;
    if (parse_unsigned("0",n,1u) || parse_unsigned("3",n,0u,2u)) return 3;
    uint64_t pattern = 1;
    if (!parse_hex64("0x0",pattern) || pattern != 0) return 4;
    if (!parse_hex64("0xffffffffffffffff",pattern) || pattern != UINT64_MAX) return 5;
    if (parse_hex64("0x",pattern) || parse_hex64("0x1z",pattern)) return 6;
    return 0;
}
