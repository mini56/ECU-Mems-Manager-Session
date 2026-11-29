#include "rosco.h"

#include <stddef.h>
#include <stdio.h>

#define CHECK_EQ(label, got, expected) \
    do { \
        size_t _g = (size_t)(got); \
        size_t _e = (size_t)(expected); \
        if (_g != _e) { \
            fprintf(stderr, "FAIL: %s = %zu, expected %zu\n", (label), _g, _e); \
            ++failures; \
        } else { \
            printf("OK: %s = %zu\n", (label), _g); \
        } \
    } while (0)

int main(void)
{
    int failures = 0;
    librosco_version version = mems_get_lib_version();

    CHECK_EQ("sizeof(mems_data_frame_80)", sizeof(mems_data_frame_80), 28);
    CHECK_EQ("sizeof(mems_data_frame_7d)", sizeof(mems_data_frame_7d), 32);
    CHECK_EQ("sizeof(mems_data)", sizeof(mems_data), 60);
    CHECK_EQ("offsetof(mems_data, engine_rpm)", offsetof(mems_data, engine_rpm), 0);
    CHECK_EQ("offsetof(mems_data, fault_codes)", offsetof(mems_data, fault_codes), 12);
    CHECK_EQ("offsetof(mems_data, iac_position)", offsetof(mems_data, iac_position), 16);
    CHECK_EQ("offsetof(mems_data, idle_error)", offsetof(mems_data, idle_error), 18);
    CHECK_EQ("offsetof(mems_data, coil_time)", offsetof(mems_data, coil_time), 22);
    CHECK_EQ("offsetof(mems_data, ignition_switch)", offsetof(mems_data, ignition_switch), 27);
    CHECK_EQ("offsetof(mems_data, dtc0)", offsetof(mems_data, dtc0), 58);
    CHECK_EQ("offsetof(mems_data, dtc1)", offsetof(mems_data, dtc1), 59);

#if defined(_WIN64)
    CHECK_EQ("sizeof(mems_info) on Win64", sizeof(mems_info), 16);
#else
    fprintf(stderr, "FAIL: self-test was not compiled for _WIN64\n");
    ++failures;
#endif

    CHECK_EQ("librosco major", version.major, 0);
    CHECK_EQ("librosco minor", version.minor, 1);
    CHECK_EQ("librosco patch", version.patch, 12);

    CHECK_EQ("MEMS_ResetECU", MEMS_ResetECU, 0xFA);
    CHECK_EQ("MEMS_ResetAdj", MEMS_ResetAdj, 0x0F);
    CHECK_EQ("MEMS_ReqData80", MEMS_ReqData80, 0x80);
    CHECK_EQ("MEMS_ReqData7D", MEMS_ReqData7D, 0x7D);
    /* Additive MEMS 1.9 K-Line exports: no hardware needed, and the two
     * original init/read exports remain independently linked unchanged. */
    if (mems_init_link_kline19(NULL, NULL, false) ||
        mems_read_kline19(NULL, NULL, false) ||
        mems_command_kline19(NULL, 0xCC, false, NULL) ||
        mems_move_iac_kline19(NULL, 0, false))
    {
        fprintf(stderr, "FAIL: K-Line functions accepted invalid session\n");
        ++failures;
    }


    /* A failed initial position read must never report position zero reached. */
    {
        mems_info disconnected = {0};
        CHECK_EQ("IAC position zero without a valid initial read",
                 mems_move_iac(&disconnected, 0), false);
        CHECK_EQ("IAC nonzero without a valid initial read",
                 mems_move_iac(&disconnected, 45), false);
    }

    /* NULL and INVALID_HANDLE_VALUE are both disconnected states. */
    {
        mems_info session = {0};
        CHECK_EQ("NULL session disconnected", mems_is_connected(NULL), false);
        CHECK_EQ("zero initialized session disconnected", mems_is_connected(&session), false);
        session.sd = INVALID_HANDLE_VALUE;
        CHECK_EQ("invalid handle disconnected", mems_is_connected(&session), false);

        mems_init(&session);
        if (!session.mutex)
        {
            fprintf(stderr, "FAIL: could not create test mutex\n");
            ++failures;
        }
        else
        {
            session.sd = NULL;
            CHECK_EQ("connect cannot succeed on NULL handle and empty path",
                     mems_connect(&session, ""), false);
            mems_cleanup(&session);
        }

        /* An event is a harmless stand-in for an already owned handle.
         * No serial device is opened by this test. */
        session.sd = CreateEventA(NULL, FALSE, FALSE, NULL);
        if (session.sd)
        {
            HANDLE original = session.sd;
            CHECK_EQ("reopen rejected", mems_openserial(&session, ""), false);
            CHECK_EQ("reopen preserves owned handle", session.sd == original, true);
            CloseHandle(original);
            if (session.sd != original && mems_is_connected(&session))
                CloseHandle(session.sd);
        }
        else
        {
            fprintf(stderr, "FAIL: could not create test event\n");
            ++failures;
        }
    }

    if (failures)
    {
        fprintf(stderr, "ABI SELFTEST FAILED: %d check(s) failed\n", failures);
        return 1;
    }

    printf("ABI SELFTEST OK\n");
    return 0;
}
