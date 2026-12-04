cmake_minimum_required(VERSION 3.20)
project(mems_manager_x64_compat LANGUAGES C CXX)

if(NOT WIN32)
    message(FATAL_ERROR "This compatibility target currently validates the Windows MEMS Manager protocol DLL ABI only.")
endif()

# One canonical ordinal table, one implementation, two isolated build trees.
# The historical librosco.dll is not overwritten or claimed as binary-compatible.
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(MEMS_DLL_ARCH x64)
    set(MEMS_DLL_DEFINITION "${CMAKE_CURRENT_SOURCE_DIR}/mems_manager_x64.def")
elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(MEMS_DLL_ARCH x86)
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/mems_manager_x64.def" MEMS_DLL_DEF_TEXT)
    string(REPLACE "LIBRARY mems_manager_x64" "LIBRARY mems_manager_x86" MEMS_DLL_DEF_TEXT "${MEMS_DLL_DEF_TEXT}")
    set(MEMS_DLL_DEFINITION "${CMAKE_CURRENT_BINARY_DIR}/mems_manager_x86.def")
    file(WRITE "${MEMS_DLL_DEFINITION}" "${MEMS_DLL_DEF_TEXT}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/mems_manager_x64.def")
else()
    message(FATAL_ERROR "An x86 or AMD64 Windows toolchain is required.")
endif()
set(MEMS_DLL_NAME "mems_manager_${MEMS_DLL_ARCH}")

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Keep the internal CMake target name 'rosco' for source/API compatibility with
# the existing application while giving both native architectures distinct
# product identities. The historical 32-bit binary remains librosco.dll.
add_library(rosco SHARED
    setup.c
    mems19_recovery.c
    protocol.c
    legacy_trace.c
    family.c
    transient_injection.c
    diagnostic_reads.c
    mode4_memory.c
    adjustment_snapshot.c
    fault_states.c
    dtc_profiles.c
    firmware_library.c
    firmware_io.c
    peta_tables.c
    firmware_analysis.c
    timed_actuator.c
    instrument_test.c
    injection_profiles.c
    injection_acquisition.c
    injection_series.c
    injection_burst.c
    protocol_catalogue.c
    lucas5as_codec.c
    lucas5as_session.c
    lucas5as_output.c
    lucas5as_learning.c
    mems19_wakeup_codec.c
    mems19_wakeup.c
    mems2j_session.c
    mems3_session.c
    rc5_session.c
    serial_adapters.c
    auto_connect.c
    "${MEMS_DLL_DEFINITION}"
)

target_link_libraries(rosco PRIVATE setupapi cfgmgr32 advapi32 bcrypt)

target_include_directories(rosco PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(rosco PRIVATE
    ROSCO_BUILD_DLL
    LIBROSCO_VER_MAJOR=3
    LIBROSCO_VER_MINOR=0
    LIBROSCO_VER_PATCH=0
)

if(MEMS_DLL_ARCH STREQUAL "x86")
    # Keep ROSCO_BUILD_DLL for real trace behavior. Let DEF alone publish
    # undecorated x86 C names at explicit ordinals, not extra decorated exports.
    target_compile_definitions(rosco PRIVATE ROSCO_EXPORTS_BY_DEF=1)
    if(MSVC)
        target_compile_options(rosco PRIVATE /Gd)
    endif()
endif()

if(MSVC)
    target_compile_options(rosco PRIVATE /W4)
else()
    target_compile_options(rosco PRIVATE -Wall -Wextra)
endif()

set_target_properties(rosco PROPERTIES
    OUTPUT_NAME "${MEMS_DLL_NAME}"
    PREFIX ""
)

add_executable(rosco_abi_selftest abi_selftest.c)
target_include_directories(rosco_abi_selftest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(rosco_abi_selftest PRIVATE rosco)

if(MSVC)
    target_compile_options(rosco_abi_selftest PRIVATE /W4)
endif()

enable_testing()
add_test(NAME rosco_abi_selftest COMMAND rosco_abi_selftest)

# Compile and link from the exact header consumed by ECU MEMS Manager,
# not only from the internal DLL header. This catches missing declarations
# and mismatched prototype/structure changes before any Setup is built.
add_executable(manager_dll_contract_selftest manager_dll_contract_selftest.cpp)
target_compile_definitions(manager_dll_contract_selftest PRIVATE MEMS_NATIVE_KLINE_19=1)
target_link_libraries(manager_dll_contract_selftest PRIVATE rosco)
set_target_properties(manager_dll_contract_selftest PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON)
add_test(NAME manager_dll_contract_selftest COMMAND manager_dll_contract_selftest)
add_executable(manager_program_header_selftest manager_dll_contract_selftest.cpp)
target_compile_definitions(manager_program_header_selftest PRIVATE TEST_PROGRAM_HEADER=1 WIN32=1 MEMS_NATIVE_KLINE_19=1)
target_link_libraries(manager_program_header_selftest PRIVATE rosco)
set_target_properties(manager_program_header_selftest PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON)
add_test(NAME manager_program_header_selftest COMMAND manager_program_header_selftest)
add_executable(dll_own_contract_selftest manager_dll_contract_selftest.cpp)
target_compile_definitions(dll_own_contract_selftest PRIVATE TEST_DLL_OWN_HEADER=1)
target_link_libraries(dll_own_contract_selftest PRIVATE rosco)
set_target_properties(dll_own_contract_selftest PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON)
add_test(NAME dll_own_contract_selftest COMMAND dll_own_contract_selftest)

# Simulated transport regression uses protocol.c unchanged with fake Win32
# I/O solely inside this offline test executable. No real COM access possible.
add_executable(serial_protocol_selftest serial_protocol_selftest.c legacy_trace.c)
add_test(NAME serial_protocol_selftest COMMAND serial_protocol_selftest)
add_executable(legacy_trace_selftest legacy_trace_selftest.c legacy_trace.c)
add_test(NAME legacy_trace_selftest COMMAND legacy_trace_selftest)

# Protocol-only C tests never open COM ports or talk to real ECUs.
add_executable(protocol_catalogue_selftest protocol_catalogue_selftest.c protocol_catalogue.c)
add_test(NAME protocol_catalogue_selftest COMMAND protocol_catalogue_selftest)
add_executable(codec_bounds_selftest codec_bounds_selftest.c protocol_catalogue.c)
add_test(NAME codec_bounds_selftest COMMAND codec_bounds_selftest)
add_executable(codec_exact_buffer_selftest codec_exact_buffer_selftest.c protocol_catalogue.c)
add_test(NAME codec_exact_buffer_selftest COMMAND codec_exact_buffer_selftest)
add_executable(codec_bitflip_test codec_bitflip_test.c protocol_catalogue.c)
add_test(NAME codec_bitflip_test COMMAND codec_bitflip_test)

# Additional independent Lucas 5AS C ABI. The protocol vector test links
# the real DLL; the transport selftest compiles the real source against
# fake Win32 serial/clock calls, so it CANNOT open any physical ECU/COM.
add_executable(dll_lucas5as_protocol_selftest lucas5as_protocol_selftest.c)
target_link_libraries(dll_lucas5as_protocol_selftest PRIVATE rosco)
add_test(NAME dll_lucas5as_protocol_selftest COMMAND dll_lucas5as_protocol_selftest)

add_executable(dll_lucas5as_session_selftest lucas5as_session_selftest.c lucas5as_codec.c)
add_test(NAME dll_lucas5as_session_selftest COMMAND dll_lucas5as_session_selftest)

# New independent MEMS 1.9 physical ISO9141 wake and same-handle D0 ID.
# The C codec test loads the DLL. The Win32 mock test compiles the same
# wake source with intercepted COM and clock functions; NO real ECU/COM.
add_executable(dll_mems19_wakeup_codec_selftest mems19_wakeup_codec_selftest.c)
target_link_libraries(dll_mems19_wakeup_codec_selftest PRIVATE rosco)
add_test(NAME dll_mems19_wakeup_codec_selftest COMMAND dll_mems19_wakeup_codec_selftest)

add_executable(dll_mems19_wakeup_selftest mems19_wakeup_selftest.c mems19_wakeup_codec.c legacy_trace.c)
add_test(NAME dll_mems19_wakeup_selftest COMMAND dll_mems19_wakeup_selftest)
add_executable(mems19_recovery_selftest mems19_recovery_selftest.c)
add_test(NAME mems19_recovery_selftest COMMAND mems19_recovery_selftest)

# Native MEMS 2J K-Line authenticated diagnostic session. The transport
# selftest includes the real source with Win32 COM and clock intercepted;
# the compiled executable cannot access any physical serial port or ECU.
add_executable(dll_mems2j_session_selftest mems2j_session_selftest.c protocol_catalogue.c)
add_test(NAME dll_mems2j_session_selftest COMMAND dll_mems2j_session_selftest)

# Independent MEMS 3 native transport, fake serial I/O regression.
add_executable(dll_mems3_session_selftest mems3_session_selftest.c protocol_catalogue.c)
add_test(NAME dll_mems3_session_selftest COMMAND dll_mems3_session_selftest)

# Independent RC5 SRS diagnostic transport (offline simulated serial regression).
add_executable(dll_rc5_session_selftest rc5_session_selftest.c protocol_catalogue.c)
add_test(NAME dll_rc5_session_selftest COMMAND dll_rc5_session_selftest)

# Read-only adapter discovery tests; no physical serial communication.
add_executable(dll_serial_adapters_selftest serial_adapters_selftest.c)
target_link_libraries(dll_serial_adapters_selftest PRIVATE setupapi cfgmgr32 advapi32)
add_test(NAME dll_serial_adapters_selftest COMMAND dll_serial_adapters_selftest)

# Engine auto-dispatch regression; all protocol and enumeration calls mocked.
add_executable(dll_auto_connect_selftest auto_connect_selftest.c legacy_trace.c protocol_catalogue.c)
add_test(NAME dll_auto_connect_selftest COMMAND dll_auto_connect_selftest)

# Offline serial simulation of the native D1/D2/F0 read transactions.
add_executable(diagnostic_reads_selftest diagnostic_reads_selftest.c)
add_test(NAME diagnostic_reads_selftest COMMAND diagnostic_reads_selftest)

add_executable(mode4_memory_selftest mode4_memory_selftest.c)
add_test(NAME mode4_memory_selftest COMMAND mode4_memory_selftest)

add_executable(adjustment_snapshot_selftest adjustment_snapshot_selftest.c)
add_test(NAME adjustment_snapshot_selftest COMMAND adjustment_snapshot_selftest)

add_executable(fault_states_selftest fault_states_selftest.c fault_states.c dtc_profiles.c)
add_test(NAME fault_states_selftest COMMAND fault_states_selftest)

add_executable(timed_actuator_selftest timed_actuator_selftest.c)
add_test(NAME timed_actuator_selftest COMMAND timed_actuator_selftest)

add_executable(injection_profiles_selftest injection_profiles_selftest.c injection_profiles.c)
add_test(NAME injection_profiles_selftest COMMAND injection_profiles_selftest)

add_executable(profile_catalogue_selftest profile_catalogue_selftest.c injection_profiles.c)
add_test(NAME profile_catalogue_selftest COMMAND profile_catalogue_selftest)

add_executable(injection_acquisition_selftest injection_acquisition_selftest.c injection_acquisition.c injection_profiles.c)
add_test(NAME injection_acquisition_selftest COMMAND injection_acquisition_selftest)

add_executable(injection_series_selftest injection_series_selftest.c)
add_test(NAME injection_series_selftest COMMAND injection_series_selftest)

add_executable(lucas5as_output_selftest lucas5as_output_selftest.c lucas5as_codec.c)
add_test(NAME lucas5as_output_selftest COMMAND lucas5as_output_selftest)

add_executable(lucas5as_learning_selftest lucas5as_learning_selftest.c)
add_test(NAME lucas5as_learning_selftest COMMAND lucas5as_learning_selftest)

add_executable(instrument_test_selftest instrument_test_selftest.c dtc_profiles.c)
add_test(NAME instrument_test_selftest COMMAND instrument_test_selftest)

add_executable(mems2j_transaction_selftest mems2j_transaction_selftest.c)
add_test(NAME mems2j_transaction_selftest COMMAND mems2j_transaction_selftest)

add_executable(injection_burst_selftest injection_burst_selftest.c injection_profiles.c)
add_test(NAME injection_burst_selftest COMMAND injection_burst_selftest)

add_executable(dtc_profiles_selftest dtc_profiles_selftest.c dtc_profiles.c)
add_test(NAME dtc_profiles_selftest COMMAND dtc_profiles_selftest)

add_executable(firmware_library_selftest firmware_library_selftest.c firmware_library.c injection_profiles.c dtc_profiles.c)
add_test(NAME firmware_library_selftest COMMAND firmware_library_selftest)

add_executable(firmware_io_selftest firmware_io_selftest.c)
target_link_libraries(firmware_io_selftest PRIVATE rosco)
add_test(NAME firmware_io_selftest COMMAND firmware_io_selftest)

add_executable(peta_tables_selftest peta_tables_selftest.c)
target_link_libraries(peta_tables_selftest PRIVATE rosco)
add_test(NAME peta_tables_selftest COMMAND peta_tables_selftest)

add_executable(firmware_analysis_selftest firmware_analysis_selftest.c)
target_link_libraries(firmware_analysis_selftest PRIVATE rosco)
add_test(NAME firmware_analysis_selftest COMMAND firmware_analysis_selftest)

# Read-only regression: D1 repetitions and coherent 0x80 variable lengths.
add_executable(transient_lengths_selftest transient_lengths_selftest.c transient_injection.c)
add_test(NAME transient_lengths_selftest COMMAND transient_lengths_selftest)
