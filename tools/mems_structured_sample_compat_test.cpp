#include "mems_structured_sample.h"
#include <vector>
int main(){
    using namespace MemsStructuredSample;
    const auto range=replayTimeRange(std::vector<double>{0,4,-3,1});
    const auto one=replayTimeRange(std::vector<double>{7});
    return range.minimum==-3&&range.maximum==4&&one.minimum==7&&one.maximum==7&&
        replayTimeDiscontinuity(4,-3)&&!replayTimeDiscontinuity(-3,1)&&
        !replayTimeDiscontinuity(1,1)&&fresh(7000,10000)&&!fresh(6999,10000)&&
        !plotColumn("frame80_raw")&&!plotColumn("frame7d_raw")&&
        !plotColumn("rpm_received_at")&&plotColumn("rpm")&&
        !plotColumn("cpu32_stack_word0_raw")&&!plotColumn("cpu32_stack_word1_raw")&&
        newReceipt(1000,0)&&newReceipt(1001,1000)&&
        !newReceipt(1000,1000)&&!newReceipt(999,1000)&&!newReceipt(0,0)&&
        !plotColumn("faults_raw")&&!plotColumn("DATA_00_RAW")&&!plotColumn("_faults_current")&&
        !plotColumn("_measurement_packets")&&!plotColumn("_measurement_packets_at")&&
        !plotColumn("_measurement_sources")&&!plotColumn("_measurement_available")&&
        !plotColumn("_measurement_field_sequence")&&
        newFieldReceipt(1000,1000,false,2,1)&&newFieldReceipt(900,1000,false,3,2)&&
        !newFieldReceipt(1000,999,true,2,2)&&!newFieldReceipt(1000,999,true,1,2)&&
        !newFieldReceipt(0,0,false,1,0)&&newFieldReceipt(1001,1000,false,0,0)&&
        !newFieldReceipt(1000,1000,false,0,0) ? 0 : 1;
}
