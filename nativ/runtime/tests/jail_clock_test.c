#include "../ui/frame_rates.h"
#include <assert.h>
int main(void) {
    unsigned rates[]={60,120,144};
    for(int i=0;i<3;i++){
        unsigned hz=rates[i];
        assert(jail_edge_us(86400ull*hz,hz)==86400000000ull);
        for(unsigned n=1;n<100000;n++){
            uint64_t t=jail_edge_us(n,hz);
            assert(jail_edges_at(t,hz)==n);
            assert(jail_edges_at(t-1,hz)==n-1);
        }
    }
}
