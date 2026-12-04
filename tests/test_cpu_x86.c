#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "cpu_x86.h"

int main(void) {
    genesis_cpu_signature_t s = genesis_cpu_signature(0x000906E9u);
    assert(s.family == 6u && s.model == 0x9Eu && s.stepping == 9u);
    s = genesis_cpu_signature(0x00A70F12u);
    assert(s.family == 25u && s.model == 0x71u && s.stepping == 2u);
    s = genesis_cpu_signature(0x000A0563u);
    assert(s.family == 5u && s.model == 6u && s.stepping == 3u);
    char vendor[13] = {0};
    assert(genesis_cpu_read(vendor, &s) && strlen(vendor) == 12u);
    for (size_t i = 0; i < 12u; ++i)
        assert((unsigned char)vendor[i] >= 32u && (unsigned char)vendor[i] <= 126u);
    puts("CPU: signature and vendor OK");
}
