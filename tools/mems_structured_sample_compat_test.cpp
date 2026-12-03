#include "mems_structured_sample.h"
int main(){
    using namespace MemsStructuredSample;
    return fresh(7000,10000)&&!fresh(6999,10000)&&
        !plotColumn("frame80_raw")&&!plotColumn("frame7d_raw")&&
        !plotColumn("rpm_received_at")&&plotColumn("rpm")&&
        newReceipt(1000,0)&&newReceipt(1001,1000)&&
        !newReceipt(1000,1000)&&!newReceipt(999,1000)&&!newReceipt(0,0)&&
        !plotColumn("faults_raw")&&!plotColumn("DATA_00_RAW")&&!plotColumn("_faults_current")&&
        !plotColumn("_measurement_packets")&&!plotColumn("_measurement_packets_at")&&
        !plotColumn("_measurement_sources")&&!plotColumn("_measurement_available") ? 0 : 1;
}
