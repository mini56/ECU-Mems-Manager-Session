#include "mems_structured_sample.h"
int main(){
    using namespace MemsStructuredSample;
    return fresh(7000,10000)&&!fresh(6999,10000)&&
        !plotColumn("frame80_raw")&&!plotColumn("frame7d_raw")&&
        !plotColumn("rpm_received_at")&&plotColumn("rpm") ? 0 : 1;
}
