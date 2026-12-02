#include "rosco.h"
#include "legacy_trace.h"

#include <stdio.h>
#include <string.h>
#include <limits.h>

/* Individual raw calls are serialized; caller must hold mems_lock()
 * over a multi-call request/reply. Win32 mutexes are recursive. */
int16_t mems_read_serial(mems_info* info, uint8_t* buffer, uint16_t quantity)
{
    uint16_t total = 0;
    if (!info || !buffer || quantity == 0 || quantity > INT16_MAX || !mems_lock(info))
        return 0;
    if (mems_is_connected(info)) {
        while (total < quantity) {
            DWORD got = 0;
            const DWORD remaining = (DWORD)(quantity - total);
            const BOOL read_ok = ReadFile(info->sd, buffer + total, remaining, &got, NULL);
            /* Trace any bounded driver-reported transfer, even on failure.
             * Failed reads still do not contribute to the successful count. */
            if (got && got <= remaining)
                mems_internal_trace_bytes(info->sd,2,(uint64_t)GetTickCount64(),buffer+total,got);
            if (!read_ok || got == 0 || got > remaining)
                break;
            total = (uint16_t)(total + (uint16_t)got);
        }
    }
    mems_unlock(info);
    if (total < quantity)
        fprintf(stderr, "mems_read_serial(): expected %u, got %u\n", (unsigned)quantity, (unsigned)total);
    return (int16_t)total;
}

int16_t mems_write_serial(mems_info* info, uint8_t* buffer, uint16_t quantity)
{
    DWORD written = 0;
    int16_t result = -1;
    if (!info || !buffer || quantity == 0 || quantity > INT16_MAX || !mems_lock(info))
        return -1;
    if (mems_is_connected(info)) {
        BOOL wrote=WriteFile(info->sd, buffer, (DWORD)quantity, &written, NULL);
        /* Retain a driver-reported partial transfer even on failure, as
         * Manager does. Never trace beyond the supplied buffer. */
        if (written && written <= quantity)
            mems_internal_trace_bytes(info->sd,1,(uint64_t)GetTickCount64(),buffer,written);
        if (wrote && written == (DWORD)quantity) result=(int16_t)written;
    }
    mems_unlock(info);
    return result;
}

bool mems_send_command(mems_info* info, uint8_t cmd)
{
    uint8_t response = 0xFF;
    bool ok=false;
    if(!mems_lock(info))return false;
    if (mems_write_serial(info, &cmd, 1) != 1) {
        fprintf(stderr, "mems_send_command(): failed to send command %02X\n", cmd);
    } else if (mems_read_serial(info, &response, 1) != 1) {
        fprintf(stderr, "mems_send_command(): did not receive echo of command %02X\n", cmd);
    } else if (response != cmd) {
        fprintf(stderr, "mems_send_command(): received nonmatching byte %02X for command %02X\n", response, cmd);
    } else ok=true;
    mems_unlock(info);
    return ok;
}

bool mems_init_link(mems_info* info, uint8_t* d0_response_buffer)
{
    uint8_t terminator = 0xFF, id[4];
    bool ok;
    if (!info || !d0_response_buffer || !mems_lock(info))
        return false;
    ok = mems_send_command(info, 0xCA) &&
         mems_send_command(info, 0x75) &&
         mems_send_command(info, MEMS_Heartbeat) &&
         mems_read_serial(info, &terminator, 1) == 1 && terminator == 0 &&
         mems_send_command(info, 0xD0) &&
         mems_read_serial(info, id, 4) == 4;
    if (ok) memcpy(d0_response_buffer, id, sizeof(id));
    mems_unlock(info);
    return ok;
}

bool mems_lock(mems_info* info)
{
    DWORD status;
    if (!info || !info->mutex)
        return false;
    status = WaitForSingleObject(info->mutex, INFINITE);
    if (status == WAIT_ABANDONED) {
        /* Ownership was acquired, but the previous transaction is suspect. */
        ReleaseMutex(info->mutex);
        return false;
    }
    return status == WAIT_OBJECT_0;
}

void mems_unlock(mems_info* info)
{
    if (info && info->mutex)
        ReleaseMutex(info->mutex);
}

bool mems_read_raw(mems_info* info,
                   mems_data_frame_80* frame80,
                   mems_data_frame_7d* frame7d)
{
    mems_raw_frames frames;
    if (!frame80 || !frame7d || !mems_read_frames(info, false, false, &frames))
        return false;
    memset(frame80, 0, sizeof(*frame80));
    memset(frame7d, 0, sizeof(*frame7d));
    memcpy(frame80, frames.frame80, frames.frame80[0] < sizeof(*frame80) ? frames.frame80[0] : sizeof(*frame80));
    memcpy(frame7d, frames.frame7d, frames.frame7d[0] < sizeof(*frame7d) ? frames.frame7d[0] : sizeof(*frame7d));
    /* bytes_in_frame is authoritative; absent suffix bytes are not measurements. */
    return true;
}

/* Decode both the historical 1.x frames and independently received K-Line
 * frames through the same mapping. Existing mems_read() behaviour is intact. */
static bool mems_decode_frames(const mems_data_frame_80* source80,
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

bool mems_read(mems_info* info, mems_data* data)
{
    mems_data_frame_80 frame80;
    mems_data_frame_7d frame7d;
    if (!info || !data || !mems_read_raw(info, &frame80, &frame7d))
        return false;
    return mems_decode_frames(&frame80, &frame7d, data);
}

/* MEMS 1.9 runs the same 1.x command set over K-Line. The KKL hardware may
 * echo our transmitted byte before the ECU echoes it again. Keep this path
 * distinct from the historical three-pin ROSCO transport. */
static bool mems19_send(mems_info* info, uint8_t command, bool local_echo)
{
    uint8_t received = 0;
    if (mems_write_serial(info, &command, 1) != 1)
        return false;
    if (local_echo)
    {
        if (mems_read_serial(info, &received, 1) != 1 || received != command)
            return false;
    }
    return mems_read_serial(info, &received, 1) == 1 && received == command;
}

/* Reuse the connected K-Line handle and consume exactly the local echo (when
 * present), the ECU echo and then the command's one-byte reply. The legacy
 * mems_send_command() remains unchanged for real ROSCO 1.x cables. */
bool mems_command_kline19(mems_info* info, uint8_t command,
                          bool local_echo, uint8_t* reply)
{
    uint8_t result = 0;
    bool ok;
    if (!info || !mems_is_connected(info) || !mems_lock(info))
        return false;
    ok = mems19_send(info, command, local_echo) &&
         mems_read_serial(info, &result, 1) == 1;
    if (ok && reply)
        *reply = result;
    mems_unlock(info);
    return ok;
}

bool mems_move_iac_kline19(mems_info* info, uint8_t desired_pos,
                           bool local_echo)
{
    uint8_t current = 0;
    bool ok = false;
    if (desired_pos > IAC_MAXIMUM || !mems_lock(info))
        return false;
    if (mems_command_kline19(info, MEMS_GetIACPosition, local_echo, &current)) {
        for (unsigned attempts = 0; attempts < 300; ++attempts) {
            uint8_t previous = current;
            bool opening = desired_pos > current;
            if (current == desired_pos) { ok = true; break; }
            if (!mems_command_kline19(info, opening ? MEMS_OpenIAC : MEMS_CloseIAC, local_echo, &current))
                break;
            // A repeated position in the step reply is not proof that the
            // counted position has stalled. Read FB once before deciding.
            // Never send another step unless the readback proves progress.
            if (current == previous && !mems_command_kline19(info, MEMS_GetIACPosition, local_echo, &current))
                break;
            if (current == desired_pos) { ok = true; break; }
            if ((opening && (current <= previous || current > desired_pos)) ||
                (!opening && (current >= previous || current < desired_pos)))
                break;
        }
    }
    mems_unlock(info);
    return ok;
}

bool mems_init_link_kline19(mems_info* info, uint8_t* ecu_id, bool local_echo)
{
    uint8_t status = 0xFF, id[4];
    bool ok;
    if (!info || !ecu_id || !mems_is_connected(info) || !mems_lock(info))
        return false;
    ok = mems19_send(info, 0xCA, local_echo) &&
         mems19_send(info, 0x75, local_echo) &&
         mems19_send(info, MEMS_Heartbeat, local_echo) &&
         mems_read_serial(info, &status, 1) == 1 && status == 0 &&
         mems19_send(info, 0xD0, local_echo) &&
         mems_read_serial(info, id, 4) == 4;
    if (ok) memcpy(ecu_id, id, sizeof(id));
    mems_unlock(info);
    return ok;
}

/* First payload byte is its announced length, including that byte.
 * Consume the actual announced length, never a hard-coded 28/32-byte read.
 * Keep original frame structures zero-initialized for optional tail fields. */
static bool mems_packet(mems_info* info, uint8_t command, bool kline,
                        bool local_echo, uint8_t output[255])
{
    uint8_t n = 0;
    if (!(kline ? mems19_send(info, command, local_echo) : mems_send_command(info, command)) ||
        mems_read_serial(info, &n, 1) != 1)
        return false;
    memset(output, 0, 255);
    output[0] = n;
    /* Receive the full announced body; field qualification belongs to decoders. */
    if (n > 1 && mems_read_serial(info, output + 1, (uint16_t)(n - 1)) != (int16_t)(n - 1))
        return false;
    return n != 0;
}

/* Independently receive one complete length-prefixed normal-mode packet.
 * No assumed measurement layout and no compulsory second request. */
bool mems_manager_rosco_read_frame(mems_info* info,bool kline,bool local_echo,uint8_t command,
    uint8_t* output,size_t capacity,size_t* length)
{
    uint8_t packet[255];
    bool ok;
    if(!info||!output||!length||!capacity||(!kline&&local_echo)||
       (command!=MEMS_ReqData80&&command!=MEMS_ReqData7D)||!mems_lock(info))return false;
    ok=mems_packet(info,command,kline,local_echo,packet);
    if(ok&&packet[0]>capacity)ok=false;
    if(ok){memcpy(output,packet,packet[0]);*length=packet[0];}
    mems_unlock(info);
    return ok;
}

bool mems_read_frames(mems_info* info, bool kline, bool local_echo, mems_raw_frames* output)
{
    mems_raw_frames frames = {0};
    bool ok = false;
    if (!info || !output || (!kline && local_echo) || !mems_lock(info))
        return false;
    if (mems_packet(info, MEMS_ReqData80, kline, local_echo, frames.frame80)) {
        ok = mems_packet(info, MEMS_ReqData7D, kline, local_echo, frames.frame7d);
        /* Retain complete 80 even when 7D fails. Never publish a truncated
         * packet; zero length denotes absence. False still means incomplete. */
        if (!ok) memset(frames.frame7d, 0, sizeof(frames.frame7d));
        *output = frames;
    }
    /* A failed first exchange may leave the wire out of sync. Do not send 7D. */
    mems_unlock(info);
    return ok;
}

bool mems_read_kline19(mems_info* info, mems_data* data, bool local_echo)
{
    mems_raw_frames frames;
    mems_data_frame_80 frame80;
    mems_data_frame_7d frame7d;
    if (!data || !mems_read_frames(info, true, local_echo, &frames))
        return false;
    if (frames.frame80[0] < sizeof(frame80) || frames.frame7d[0] < sizeof(frame7d))
        return false;
    memcpy(&frame80, frames.frame80, sizeof(frame80));
    memcpy(&frame7d, frames.frame7d, sizeof(frame7d));
    return mems_decode_frames(&frame80, &frame7d, data);
}

bool mems_read_iac_position(mems_info* info, uint8_t* position)
{
    bool status = false;
    uint8_t received = 0;

    if (!info || !position)
        return false;

    if (mems_lock(info))
    {
        status = mems_send_command(info, MEMS_GetIACPosition) &&
                 mems_read_serial(info, &received, 1) == 1;
        if(status)*position=received;
        mems_unlock(info);
    }

    return status;
}

bool mems_move_iac(mems_info* info, uint8_t desired_pos)
{
    uint8_t current = 0;
    bool ok = false;
    if (desired_pos > IAC_MAXIMUM || !mems_lock(info))
        return false;
    if (mems_read_iac_position(info, &current)) {
        for (unsigned attempts = 0; attempts < 300; ++attempts) {
            uint8_t previous = current;
            bool opening = desired_pos > current;
            if (current == desired_pos) { ok = true; break; }
            if (!mems_test_actuator(info, opening ? MEMS_OpenIAC : MEMS_CloseIAC, &current))
                break;
            // A repeated position in the step reply is not proof that the
            // counted position has stalled. Read FB once before deciding.
            // Never send another step unless the readback proves progress.
            if (current == previous && !mems_read_iac_position(info, &current))
                break;
            if (current == desired_pos) { ok = true; break; }
            if ((opening && (current <= previous || current > desired_pos)) ||
                (!opening && (current >= previous || current < desired_pos)))
                break;
        }
    }
    mems_unlock(info);
    return ok;
}

bool mems_test_actuator(mems_info* info, actuator_cmd cmd, uint8_t* data)
{
    bool status = false;
    uint8_t response = 0x00;

    if (!info || (unsigned int)cmd > UINT8_MAX)
        return false;

    if (mems_lock(info))
    {
        if (mems_send_command(info, (uint8_t)cmd) &&
            mems_read_serial(info, &response, 1) == 1)
        {
            if (data)
                *data = response;
            status = true;
        }
        mems_unlock(info);
    }

    return status;
}

static bool send_command_with_one_byte_reply(mems_info* info, uint8_t cmd)
{
    bool status = false;
    uint8_t response = 0xFF;

    if (!info)
        return false;

    if (mems_lock(info))
    {
        status = mems_send_command(info, cmd) &&
                 mems_read_serial(info, &response, 1) == 1;
        mems_unlock(info);
    }

    return status;
}

/* All four original commands were verified against the 63,161-byte
 * LeopoldG x86 DLL. Returning true means a byte was received, not
 * independently verified nonvolatile storage.
 */
bool mems_Save(mems_info* info)
{
    return send_command_with_one_byte_reply(info, MEMS_Save);
}

bool mems_save_adjustments(mems_info* info)
{
    return mems_Save(info);
}

bool mems_reset_ADJ(mems_info* info)
{
    return send_command_with_one_byte_reply(info, MEMS_ResetECU);
}

bool mems_reset_EMI(mems_info* info)
{
    return send_command_with_one_byte_reply(info, MEMS_ResetEMI);
}

bool mems_clear_faults(mems_info* info)
{
    return send_command_with_one_byte_reply(info, MEMS_ClearFaults);
}

/* FIXED ECU-MEMS-MANAGER-SESSION FUNCTIONAL CONTRACT (2026-11-22):
 * 0x0F = reset user-adjustable settings (Reset Adjustments).
 * 0xFA = clear computed/learned ECU parameters (Reset ECU in Manager UI).
 * These meanings were selected by the user and match the MemsFCR command
 * mapping. NEVER silently swap them or interpret 0xFA as an ECU reboot.
 * LeopoldG-45 called 0xAF "Reset ECU"; its distinct command is exported
 * separately. Preserve the two existing Manager entrypoints and ABI.
 */
bool mems_reset_ECU(mems_info* info)
{
    return mems_reset_ADJ(info); /* Manager legacy reset ECU: 0xFA */
}

bool mems_reset_adjustments(mems_info* info)
{
    return mems_reset_EMI(info); /* Manager legacy adjustments: 0x0F */
}

/* An explicit, additive entrypoint for the distinct LeopoldG ECU=AF command.
 * It is never substituted silently for Manager's existing reset action.
 */
bool mems_reset_ECU_leopold(mems_info* info)
{
    return send_command_with_one_byte_reply(info, MEMS_ResetECULeopold);
}

/* Exact legacy wrappers: existing actuator transport transmits the
 * one-byte command, validates echo and receives the one-byte result.
 * These exports restore original API names without duplicating serial I/O.
 */
#define ROSCO_LEGACY_WRAPPER(symbol, command) \
    bool symbol(mems_info* info, uint8_t* reply) \
    { \
        return mems_test_actuator(info, command, reply); \
    }

ROSCO_LEGACY_WRAPPER(mems_fuel_trim_plus, MEMS_FuelTrimPlus)
ROSCO_LEGACY_WRAPPER(mems_fuel_trim_minus, MEMS_FuelTrimMinus)
ROSCO_LEGACY_WRAPPER(mems_idle_decay_plus, MEMS_IdleDecayPlus)
ROSCO_LEGACY_WRAPPER(mems_idle_decay_minus, MEMS_IdleDecayMinus)
ROSCO_LEGACY_WRAPPER(mems_idle_speed_plus, MEMS_IdleSpeedPlus)
ROSCO_LEGACY_WRAPPER(mems_idle_speed_minus, MEMS_IdleSpeedMinus)
ROSCO_LEGACY_WRAPPER(mems_ignition_advance_plus, MEMS_IgnitionAdvancePlus)
ROSCO_LEGACY_WRAPPER(mems_ignition_advance_minus, MEMS_IgnitionAdvanceMinus)
ROSCO_LEGACY_WRAPPER(mems_OpenIAC, MEMS_OpenIAC)
ROSCO_LEGACY_WRAPPER(mems_CloseIAC, MEMS_CloseIAC)
ROSCO_LEGACY_WRAPPER(mems_Purge_Valve_On, MEMS_PurgeValveOn)
ROSCO_LEGACY_WRAPPER(mems_Purge_Valve_Off, MEMS_PurgeValveOff)
ROSCO_LEGACY_WRAPPER(mems_O2Heater_On, MEMS_O2HeaterOn)
ROSCO_LEGACY_WRAPPER(mems_O2Heater_Off, MEMS_O2HeaterOff)
ROSCO_LEGACY_WRAPPER(mems_Boost_Valve_On, MEMS_BoostValveOn)
ROSCO_LEGACY_WRAPPER(mems_Boost_Valve_Off, MEMS_BoostValveOff)
ROSCO_LEGACY_WRAPPER(mems_Fan1_On, MEMS_Fan1On)
ROSCO_LEGACY_WRAPPER(mems_Fan1_Off, MEMS_Fan1Off)
ROSCO_LEGACY_WRAPPER(mems_Fan2_On, MEMS_Fan2On)
ROSCO_LEGACY_WRAPPER(mems_Fan2_Off, MEMS_Fan2Off)
#undef ROSCO_LEGACY_WRAPPER

/* Additional fuel adaptation channel: NOT an injector pulse/fire command. */
bool mems_fuel_trim_2_plus(mems_info* info,uint8_t* reply)
{
    return mems_test_actuator(info,MEMS_FuelTrim2Plus,reply);
}
bool mems_fuel_trim_2_minus(mems_info* info,uint8_t* reply)
{
    return mems_test_actuator(info,MEMS_FuelTrim2Minus,reply);
}

/* Manager Session 264 contract: signed physical Fahrenheit, no 8-bit wrap. */
int16_t temperature_value_to_degrees_f(uint8_t value)
{
    return (int16_t)((9 * ((int)value - 55) + 160) / 5);
}

/* Current Manager aliases, no extra command or duplicated transport. */
bool mems_save(mems_info* info) { return mems_Save(info); }
bool mems_reset_emi(mems_info* info) { return mems_reset_EMI(info); }
bool mems_reset_ECU_rosco45(mems_info* info) { return mems_reset_ECU_leopold(info); }

bool mems_heartbeat(mems_info* info)
{
    return send_command_with_one_byte_reply(info, MEMS_Heartbeat);
}
