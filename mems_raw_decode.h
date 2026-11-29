#pragma once
/* Internal shared decoder. Include the appropriate rosco.h first. */
#include <string.h>

static inline bool mems_decode_frames(const mems_data_frame_80* source80,
                               const mems_data_frame_7d* source7d,
                               mems_data* data)
{
    if (!source80 || !source7d || !data ||
        source80->bytes_in_frame < sizeof(*source80) || source7d->bytes_in_frame < sizeof(*source7d))
        return false;

    const mems_data_frame_80 dframe80 = *source80;
    const mems_data_frame_7d dframe7d = *source7d;

    /* This mapping is reconstructed from the actual 49,672-byte DLL.
     * It deliberately preserves the Haro 60-byte raw-oriented structure:
     * values such as temperatures, battery, ignition advance and coil time
     * are not converted here.  ECU MEMS Manager applies its own decoding. */
    memset(data, 0, sizeof(*data));

    data->engine_rpm = (uint16_t)(((uint16_t)dframe80.engine_rpm_hi << 8) |
                                  (uint16_t)dframe80.engine_rpm_lo);
    data->coolant_temp = dframe80.coolant_temp;
    data->ambient_temp = dframe80.ambient_temp;
    data->intake_air_temp = dframe80.intake_air_temp;
    data->fuel_temp = dframe80.fuel_temp;
    data->map_kpa = dframe80.map_kpa;
    data->battery_voltage = dframe80.battery_voltage;
    data->throttle_pot = dframe80.throttle_pot;
    data->idle_switch = dframe80.idle_switch;
    data->uk1 = dframe80.uk1;
    data->park_neutral_switch = dframe80.park_neutral_switch;
    data->fault_codes = 0;
    data->idle_set_point = dframe80.idle_set_point;
    data->idle_hot = dframe80.idle_hot;
    data->uk2 = dframe80.uk2;
    data->iac_position = dframe80.iac_position;
    data->idle_error = (uint16_t)(((uint16_t)dframe80.idle_error_hi << 8) |
                                  (uint16_t)dframe80.idle_error_lo);
    data->ignition_advance_offset = dframe80.ignition_advance_offset;
    data->ignition_advance = dframe80.ignition_advance;
    data->coil_time = (uint16_t)(((uint16_t)dframe80.coil_time_hi << 8) |
                                 (uint16_t)dframe80.coil_time_lo);
    data->uk3 = dframe80.uk3;
    data->uk4 = dframe80.uk4;
    data->uk5 = dframe80.uk5;

    data->ignition_switch = dframe7d.ignition_switch;
    data->throttle_angle = dframe7d.throttle_angle;
    data->uk6 = dframe7d.uk6;
    data->air_fuel_ratio = dframe7d.air_fuel_ratio;
    data->dtc2 = dframe7d.fault_code0;
    data->lambda_voltage = dframe7d.lambda_voltage;
    data->lambda_sensor_frequency = dframe7d.lambda_sensor_frequency;
    data->lambda_sensor_dutycycle = dframe7d.lambda_sensor_dutycycle;
    data->lambda_sensor_status = dframe7d.lambda_sensor_status;
    data->closed_loop = dframe7d.closed_loop;
    data->long_term_fuel_trim = dframe7d.long_term_fuel_trim;
    data->short_term_fuel_trim = dframe7d.short_term_fuel_trim;
    data->carbon_canister_dutycycle = dframe7d.carbon_canister_dutycycle;
    data->dtc3 = dframe7d.fault_code1;
    data->idle_base_pos = dframe7d.idle_base_pos;
    data->uk7 = dframe7d.uk7;
    data->dtc4 = dframe7d.uk8;
    data->ignition_advance2 = dframe7d.ignition_advance2;
    data->idle_speed_offset = dframe7d.uk9;
    data->idle_error2 = dframe7d.idle_error2;
    data->uk10 = dframe7d.uk10;
    data->dtc5 = dframe7d.fault_code4;
    data->uk11 = dframe7d.uk11;
    data->uk12 = dframe7d.uk12;
    data->uk13 = dframe7d.uk13;
    data->uk14 = dframe7d.uk14;
    data->uk15 = dframe7d.uk15;
    data->uk16 = dframe7d.uk16;
    data->uk1A = dframe7d.uk1A;
    data->uk1B = dframe7d.uk1B;
    data->uk1C = dframe7d.uk1C;

    data->dtc0 = dframe80.dtc0;
    data->dtc1 = dframe80.dtc1;

    if (dframe80.dtc0 & 0x01)
        data->fault_codes |= (uint8_t)(1u << 0);
    if (dframe80.dtc0 & 0x02)
        data->fault_codes |= (uint8_t)(1u << 1);
    if (dframe80.dtc1 & 0x02)
        data->fault_codes |= (uint8_t)(1u << 2);
    if (dframe80.dtc1 & 0x80)
        data->fault_codes |= (uint8_t)(1u << 3);

    return true;
}

/* Decode only a complete pair; the raw API preserves the actual lengths. */
static inline bool mems_decode_raw_pair(const mems_raw_frames* frames, mems_data* data)
{
    mems_data_frame_80 a;
    mems_data_frame_7d b;
    if (!frames || !data || frames->frame80[0] < sizeof(a) || frames->frame7d[0] < sizeof(b))
        return false;
    memcpy(&a, frames->frame80, sizeof(a));
    memcpy(&b, frames->frame7d, sizeof(b));
    return mems_decode_frames(&a, &b, data);
}
