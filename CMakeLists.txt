cmake_minimum_required(VERSION 3.16)

set(PROJECTNAME "ECU_Mems_Manager")
string(TOLOWER ${PROJECTNAME} PNAME)
project(${PNAME} CXX)
add_definitions(-DPROJECTNAME="${PROJECTNAME}")
set(VER_MAJOR 1)
set(VER_MINOR 6)
set(VER_PATCH 0)
set(APP_BUILD_NUMBER "local")
if(DEFINED ENV{MEMS_BUILD_NUMBER} AND NOT "$ENV{MEMS_BUILD_NUMBER}" STREQUAL "")
    set(APP_BUILD_NUMBER "$ENV{MEMS_BUILD_NUMBER}")
endif()
if(APP_BUILD_NUMBER MATCHES "^[0-9]+$")
    math(EXPR VER_MINOR "${APP_BUILD_NUMBER} / 100")
    math(EXPR VER_PATCH "${APP_BUILD_NUMBER} % 100")
endif()
set(APP_VERSION "${VER_MAJOR}.${VER_MINOR}.${VER_PATCH}")
set(APP_COMMIT_SHA "local")
if(DEFINED ENV{GITHUB_SHA} AND NOT "$ENV{GITHUB_SHA}" STREQUAL "")
    string(SUBSTRING "$ENV{GITHUB_SHA}" 0 7 APP_COMMIT_SHA)
endif()
add_compile_definitions(APP_NAME="ECU MEMS Manager SESSION" APP_VERSION="${APP_VERSION}" APP_BUILD_NUMBER="${APP_BUILD_NUMBER}" APP_COMMIT_SHA="${APP_COMMIT_SHA}")
add_definitions("-DVER_MAJOR=${VER_MAJOR}" "-DVER_MINOR=${VER_MINOR}" "-DVER_PATCH=${VER_PATCH}")
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
find_package(Qt5 REQUIRED COMPONENTS Widgets SerialPort Charts Sql Network)
# Fast, deterministic identity-routing guard. Independent of ONNX, Windows
# Shell, RAVE packs and the installed ECU database.
add_executable(mems_ecu_reference_routing_selftest
    expert/IaMemsEcuReferenceRoutingSelfTest.cpp
    expert/IaMemsEcuReferenceRouting.h)
target_link_libraries(mems_ecu_reference_routing_selftest PRIVATE Qt5::Core)
if(MSVC)
    target_compile_options(mems_ecu_reference_routing_selftest PRIVATE /utf-8)
endif()
include_directories("${CMAKE_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/qledindicator" "${CMAKE_SOURCE_DIR}/analogwidgets" "${CMAKE_SOURCE_DIR}/ecu" "${CMAKE_CURRENT_BINARY_DIR}")

option(MEMS_USE_BUNDLED_LIBROSCO_X64 "Build and link the verified source-controlled native librosco implementation" OFF)
if(MEMS_USE_BUNDLED_LIBROSCO_X64)
    if(NOT WIN32)
        message(FATAL_ERROR "MEMS_USE_BUNDLED_LIBROSCO_X64 currently targets Windows only")
    endif()
    enable_language(C)
    add_compile_definitions(WIN32)
    add_subdirectory(librosco-x64)
endif()

if(APPLE)
    enable_testing()
    enable_language(C)
    add_subdirectory(librosco-macos)
    find_package(OpenSSL REQUIRED COMPONENTS Crypto)
endif()

# Native ECU trace selftest: no ECU, no COM device and no actuator command.
if(WIN32)
    add_executable(ecu_communication_log_selftest
        ECUCommunicationLogSelfTest.cpp ecucommunicationlog.cpp)
    target_link_libraries(ecu_communication_log_selftest PRIVATE Qt5::Core)
    add_test(NAME ecu_communication_log_selftest COMMAND ecu_communication_log_selftest)
endif()

option(MEMS_USE_ONNX_GENAI "Use native ONNX Runtime GenAI for IA MEMS" OFF)
set(ORT_GENAI_INCLUDE_DIR "" CACHE PATH "Directory containing ort_genai_c.h")
set(ORT_GENAI_LIBRARY "" CACHE FILEPATH "ONNX Runtime GenAI import library")
if(MEMS_USE_ONNX_GENAI)
    if(NOT WIN32)
        message(FATAL_ERROR "MEMS_USE_ONNX_GENAI currently targets Windows x64 only")
    endif()
    if(NOT EXISTS "${ORT_GENAI_INCLUDE_DIR}/ort_genai_c.h")
        message(FATAL_ERROR "ORT_GENAI_INCLUDE_DIR does not contain ort_genai_c.h: ${ORT_GENAI_INCLUDE_DIR}")
    endif()
    if(NOT EXISTS "${ORT_GENAI_LIBRARY}")
        message(FATAL_ERROR "ORT_GENAI_LIBRARY not found: ${ORT_GENAI_LIBRARY}")
    endif()
    message(STATUS "IA MEMS native engine: ONNX Runtime GenAI C API")
endif()

configure_file("${CMAKE_SOURCE_DIR}/help.html.in" "${CMAKE_SOURCE_DIR}/help.html")
configure_file("${CMAKE_SOURCE_DIR}/help_en.html.in" "${CMAKE_SOURCE_DIR}/help_en.html")
configure_file("${CMAKE_SOURCE_DIR}/help_de.html.in" "${CMAKE_SOURCE_DIR}/help_de.html")
configure_file("${CMAKE_SOURCE_DIR}/help_nl.html.in" "${CMAKE_SOURCE_DIR}/help_nl.html")
configure_file("${CMAKE_SOURCE_DIR}/help_ja.html.in" "${CMAKE_SOURCE_DIR}/help_ja.html")
configure_file("${CMAKE_SOURCE_DIR}/help_pt.html.in" "${CMAKE_SOURCE_DIR}/help_pt.html")
configure_file("${CMAKE_SOURCE_DIR}/help_it.html.in" "${CMAKE_SOURCE_DIR}/help_it.html")
configure_file("${CMAKE_SOURCE_DIR}/help_es.html.in" "${CMAKE_SOURCE_DIR}/help_es.html")
set(SOURCES
    main.cpp i18n.cpp i18n.h sessionprogramupdate.cpp sessionprogramupdate.h memsinterface.cpp memsinterface_dispatch.cpp memsinterface.h mems2jprotocol.h mems3protocol.h rc5protocol.h lucas5asprotocol.h lucas5asreader.h lucas5asconfiguration.h lucas5asplipmonitor.h othercontrolunitstab.h overviewramlive.cpp mappedinjection.cpp injectionramtest.cpp injectionramtestlogger.cpp memslogic.cpp database/DatabaseSeed.cpp
    helpviewer.cpp taskbarautohide.cpp taskbarautohide.h logger.cpp ecucommunicationlog.cpp serialdevenumerator.cpp splashprogress.cpp mainwindow.cpp aboutbox.cpp
    optionsdialog.cpp summarytab.cpp diagnosticpanel.cpp analysistab.cpp captureviewer.cpp captureviewer.h
    tooltipbubblemanager.cpp tooltipbubblemanager.h scr/ecu/ecumanager.cpp scr/ecu/ecumanager.h
    qledindicator/qledindicator.cpp analogwidgets/led.cpp analogwidgets/functions.cpp
    analogwidgets/widgetwithbackground.cpp analogwidgets/manometer.cpp analogwidgets/abstractmeter.cpp
    analogwidgets/manometer100.cpp analogwidgets/abstractmeter100.cpp analogwidgets/manometer900.cpp
    analogwidgets/abstractmeter900.cpp mainwindow.ui resources.qrc database/DatabaseManager.cpp
    database/MemsReferenceDatabase.cpp database/MemsReferenceDatabase.h database/MemsReferencePackageRefresh.cpp
    database/MemsDocumentaryRepository.cpp database/MemsDocumentaryRepository.h
    database/MemsDocumentaryImageViewer.cpp database/MemsDocumentaryImageViewer.h
    database/MemsDocumentaryPackCatalog.cpp database/MemsDocumentaryPackCatalog.h
    database/MemsDocumentaryUpdateDialog.cpp database/MemsDocumentaryUpdateDialog.h
    database/MemsDocumentaryLocalInstaller.cpp database/MemsDocumentaryLocalInstaller.h
    database/MemsDocumentaryEncryptedPack.cpp database/MemsDocumentaryEncryptedPack.h
    database/MemsDocumentaryWindowsTransport.cpp database/MemsDocumentaryWindowsTransport.h
    database/MemsGlobalSearchIndex.cpp database/MemsGlobalSearchIndex.h database/MemsDatabaseExplorerV2.cpp
    database/MemsDatabaseUniversalAccess.cpp database/MemsDatabaseUniversalAccess.h database/MemsReferenceLanguageSync.cpp
    database/MemsDatabaseBrowser.cpp database/MemsDatabaseBrowser.h
    expert/IaMemsDocumentaryPipeline.cpp expert/IaMemsDocumentaryPipeline.h
    iamemstab.cpp iamemstab.h
    expert/IaResponseLogic.h expert/IaMemsService.cpp expert/IaMemsService.h expert/IaMemsNaContext.h
    expert/IaMemsLibraryBridge.cpp expert/IaMemsLibraryBridge.h expert/IaMemsLibraryIntegration.cpp
    expert/IaMemsDiagramCatalog.cpp expert/IaMemsDiagramCatalog.h
    expert/ExpertEngine.cpp expert/ExpertEngine.h expert/ExpertKnowledgeReader.cpp expert/ExpertKnowledgeReader.h
    expert/ExpertTypes.h expert/LocalAiClient.cpp expert/LocalAiClient.h
    uishell.cpp uishell.h uishellsmoketest.cpp uishellsmoketest.h overviewpage.cpp overviewpage.h ecupages.cpp ecupages.h
    rawpage.cpp rawpage.h darkstyle.cpp
    settingspage.cpp settingspage.h
    singleinstance.cpp singleinstance.h nativewindowstyle.cpp nativewindowstyle.h)
add_executable(${PNAME} ${SOURCES})
# The program's keyed catalogues travel with its EXE. An older installation
# can still supply additional external entries, but cannot replace current UI keys.
file(GLOB_RECURSE SESSION_I18N_FILES CONFIGURE_DEPENDS
    RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/translations"
    "${CMAKE_CURRENT_SOURCE_DIR}/translations/*.json")
set(SESSION_I18N_QRC "${CMAKE_CURRENT_BINARY_DIR}/session-i18n.qrc")
file(WRITE "${SESSION_I18N_QRC}" "<RCC>\n<qresource prefix=\"/session-translations\">\n")
foreach(CATALOG IN LISTS SESSION_I18N_FILES)
    file(APPEND "${SESSION_I18N_QRC}"
        "<file alias=\"${CATALOG}\">${CMAKE_CURRENT_SOURCE_DIR}/translations/${CATALOG}</file>\n")
endforeach()
file(APPEND "${SESSION_I18N_QRC}" "</qresource>\n</RCC>\n")
target_sources(${PNAME} PRIVATE "${SESSION_I18N_QRC}")
if(APPLE)
    target_compile_definitions(${PNAME} PRIVATE MEMS_NATIVE_KLINE_19=1)
    set_target_properties(${PNAME} PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "ECU MEMS Manager"
        MACOSX_BUNDLE_GUI_IDENTIFIER "org.ecumems.manager"
        MACOSX_BUNDLE_BUNDLE_VERSION "${APP_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${APP_VERSION}")
endif()
if(MEMS_USE_BUNDLED_LIBROSCO_X64)
    # The K-Line specific entrypoints exist only in the source-built x64 DLL.
    target_compile_definitions(${PNAME} PRIVATE MEMS_NATIVE_KLINE_19=1)
    # Compile, link and execute the existing 60-byte ROSCO ABI check along
    # with the additive K-Line symbol checks before distributing a Setup.
    add_dependencies(${PNAME} rosco_abi_selftest)
    add_custom_command(TARGET ${PNAME} POST_BUILD
        COMMAND "$<TARGET_FILE:rosco_abi_selftest>")
endif()

# Screenshots supplied later under docs/aide/images are automatically
# embedded as Qt resources in every Windows Setup, so the help stays offline.
file(GLOB HELP_SCREENSHOTS CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/docs/aide/images/*.png"
    "${CMAKE_SOURCE_DIR}/docs/aide/images/*.jpg"
    "${CMAKE_SOURCE_DIR}/docs/aide/images/*.jpeg")
if(HELP_SCREENSHOTS)
    set(HELP_SCREENSHOTS_QRC "${CMAKE_CURRENT_BINARY_DIR}/mems-help-illustrations.qrc")
    file(WRITE "${HELP_SCREENSHOTS_QRC}" "<RCC>\n<qresource prefix=\"/help/images\">\n")
    foreach(SCREENSHOT IN LISTS HELP_SCREENSHOTS)
        get_filename_component(SCREENSHOT_NAME "${SCREENSHOT}" NAME)
        # Exclude the outdated Injection illustration until a corrected capture is supplied.
        if(SCREENSHOT_NAME STREQUAL "Capture d’écran (910).png")
            continue()
        endif()
        file(APPEND "${HELP_SCREENSHOTS_QRC}"
            "<file alias=\"${SCREENSHOT_NAME}\">${SCREENSHOT}</file>\n")
    endforeach()
    file(APPEND "${HELP_SCREENSHOTS_QRC}" "</qresource>\n</RCC>\n")
    target_sources(${PNAME} PRIVATE "${HELP_SCREENSHOTS_QRC}")
endif()
if(WIN32)
    target_link_libraries(${PNAME} PRIVATE bcrypt winhttp shell32)
elseif(APPLE)
    target_link_libraries(${PNAME} PRIVATE OpenSSL::Crypto)
endif()
target_sources(${PNAME} PRIVATE ${CMAKE_SOURCE_DIR}/desktopshortcut.cpp ${CMAKE_SOURCE_DIR}/desktopshortcut.h)

if(MEMS_USE_ONNX_GENAI)
    target_compile_definitions(${PNAME} PRIVATE MEMS_USE_ONNX_GENAI=1)
    target_include_directories(${PNAME} PRIVATE "${ORT_GENAI_INCLUDE_DIR}")
    target_link_libraries(${PNAME} PRIVATE "${ORT_GENAI_LIBRARY}")

    add_executable(local_ai_onnx_selftest
        expert/LocalAiOnnxSelfTest.cpp
        expert/LocalAiClient.cpp expert/LocalAiClient.h
        i18n.cpp i18n.h)
    target_compile_definitions(local_ai_onnx_selftest PRIVATE MEMS_USE_ONNX_GENAI=1)
    target_include_directories(local_ai_onnx_selftest PRIVATE "${CMAKE_SOURCE_DIR}" "${ORT_GENAI_INCLUDE_DIR}")
    target_link_libraries(local_ai_onnx_selftest PRIVATE Qt5::Widgets "${ORT_GENAI_LIBRARY}")
    add_dependencies(${PNAME} local_ai_onnx_selftest)
endif()

add_executable(mems_extended_dtc_selftest memsextendeddtc_test.cpp memsextendeddtc.h)
add_dependencies(${PNAME} mems_extended_dtc_selftest)
add_custom_command(TARGET ${PNAME} POST_BUILD COMMAND "$<TARGET_FILE:mems_extended_dtc_selftest>")

add_executable(protocol_context_selftest protocolcontext_test.cpp protocolcontext.h)
add_dependencies(${PNAME} protocol_context_selftest)
add_custom_command(TARGET ${PNAME} POST_BUILD
    COMMAND "$<TARGET_FILE:protocol_context_selftest>")

# Synthetic MEMS 2J read-only K-Line frames and decoders (no ECU required).
add_executable(mems2j_protocol_selftest mems2jprotocol_test.cpp mems2jprotocol.h)
target_link_libraries(mems2j_protocol_selftest PRIVATE Qt5::Core Qt5::SerialPort)
if(MSVC)
    target_compile_options(mems2j_protocol_selftest PRIVATE /utf-8)
endif()
add_dependencies(${PNAME} mems2j_protocol_selftest)
add_custom_command(TARGET ${PNAME} POST_BUILD
    COMMAND "$<TARGET_FILE:mems2j_protocol_selftest>")

# Pure Lucas 5AS normal-mode wake and read-only status decoder test.
# Independent of ECU connection and of RC5, MEMS, ROSCO and key programming.
add_executable(lucas5as_protocol_selftest
    lucas5asprotocol_test.cpp lucas5asprotocol.h lucas5asconfiguration.h)
target_link_libraries(lucas5as_protocol_selftest PRIVATE Qt5::Core)
add_dependencies(${PNAME} lucas5as_protocol_selftest)
add_custom_command(TARGET ${PNAME} POST_BUILD
    COMMAND "$<TARGET_FILE:lucas5as_protocol_selftest>")

# Read-only PLIP byte transition self-test (no cable or ECU required).
add_executable(lucas5as_plip_selftest
    lucas5asplipmonitor_test.cpp lucas5asplipmonitor.h)
target_link_libraries(lucas5as_plip_selftest PRIVATE Qt5::Core)
add_dependencies(${PNAME} lucas5as_plip_selftest)
add_custom_command(TARGET ${PNAME} POST_BUILD
    COMMAND "$<TARGET_FILE:lucas5as_plip_selftest>")

# Synthetic RC5 SRS packet and complete/historic fault decoding, no ECU needed.
add_executable(rc5_protocol_selftest rc5protocol_test.cpp rc5protocol.h)
target_link_libraries(rc5_protocol_selftest PRIVATE Qt5::Core Qt5::SerialPort)
add_dependencies(${PNAME} rc5_protocol_selftest)
add_custom_command(TARGET ${PNAME} POST_BUILD
    COMMAND "$<TARGET_FILE:rc5_protocol_selftest>")

# Synthetic MEMS 3 XOR/8E1 packet and sensor/DTC checks, without a real ECU.
add_executable(mems3_protocol_selftest mems3protocol_test.cpp mems3protocol.h)
target_link_libraries(mems3_protocol_selftest PRIVATE Qt5::Core Qt5::SerialPort)
add_dependencies(${PNAME} mems3_protocol_selftest)
add_custom_command(TARGET ${PNAME} POST_BUILD
    COMMAND "$<TARGET_FILE:mems3_protocol_selftest>")

# Simulated MEMS 1.9 wake-up and cable-selection checks: no ECU required.
add_executable(mems19_protocol_selftest
    mems19protocol_test.cpp mems19protocol.h serialadapterdetector.h)
target_link_libraries(mems19_protocol_selftest PRIVATE Qt5::Core Qt5::SerialPort)
add_dependencies(${PNAME} mems19_protocol_selftest)
add_custom_command(TARGET ${PNAME} POST_BUILD
    COMMAND "$<TARGET_FILE:mems19_protocol_selftest>")


add_executable(ia_response_selftest
    expert/IaResponseLogicTest.cpp
    expert/IaResponseLogic.h)
target_link_libraries(ia_response_selftest PRIVATE Qt5::Core)
add_dependencies(${PNAME} ia_response_selftest)

add_executable(ia_mems_diagram_selftest
    expert/IaMemsDiagramSelfTest.cpp
    expert/IaMemsDiagramCatalog.cpp expert/IaMemsDiagramCatalog.h)
target_compile_definitions(ia_mems_diagram_selftest PRIVATE
    MEMS_SOURCE_REFERENCE_DIR="${CMAKE_SOURCE_DIR}/database/reference")
target_link_libraries(ia_mems_diagram_selftest PRIVATE Qt5::Core)
add_dependencies(${PNAME} ia_mems_diagram_selftest)

add_executable(mems_documentary_selftest
    database/MemsDocumentaryRepositorySelfTest.cpp
    database/MemsDocumentaryRepository.cpp database/MemsDocumentaryRepository.h
    database/MemsDocumentaryPackCatalog.cpp database/MemsDocumentaryPackCatalog.h)
target_compile_definitions(mems_documentary_selftest PRIVATE MEMS_DOCUMENTARY_SELFTEST=1)
target_link_libraries(mems_documentary_selftest PRIVATE Qt5::Core Qt5::Sql)
# Compiled against exactly the same SQLite reader used by the user-facing
# database page and IA MEMS.  Only this test target can override the
# production database path with MEMS_DOCUMENTARY_DB.
# Test d'intention en français sur le vrai schéma documentaire multimanuel.
add_executable(mems_documentary_native_intent_selftest
    database/MemsDocumentaryNativeIntentSelfTest.cpp
    database/MemsDocumentaryRepository.cpp database/MemsDocumentaryRepository.h
    database/MemsDocumentaryPackCatalog.cpp database/MemsDocumentaryPackCatalog.h)
target_compile_definitions(mems_documentary_native_intent_selftest PRIVATE MEMS_DOCUMENTARY_SELFTEST=1)
target_link_libraries(mems_documentary_native_intent_selftest PRIVATE Qt5::Core Qt5::Sql)

# One reader contract for existing and future FR/EN documentary sources.
add_executable(mems_documentary_multilingual_selftest
    database/MemsDocumentaryMultilingualSelfTest.cpp
    database/MemsDocumentaryRepository.cpp database/MemsDocumentaryRepository.h
    database/MemsDocumentaryPackCatalog.cpp database/MemsDocumentaryPackCatalog.h)
target_compile_definitions(mems_documentary_multilingual_selftest PRIVATE MEMS_DOCUMENTARY_SELFTEST=1)
target_link_libraries(mems_documentary_multilingual_selftest PRIVATE Qt5::Core Qt5::Sql)
if(MSVC)
    target_compile_options(mems_documentary_multilingual_selftest PRIVATE /utf-8)
endif()

# Validate the *actual* complete FR and EN language packs, never test data.
add_executable(mems_documentary_real_language_selftest
    database/MemsDocumentaryRealLanguageSelfTest.cpp
    database/MemsDocumentaryRepository.cpp database/MemsDocumentaryRepository.h
    database/MemsDocumentaryPackCatalog.cpp database/MemsDocumentaryPackCatalog.h)
target_compile_definitions(mems_documentary_real_language_selftest PRIVATE MEMS_DOCUMENTARY_SELFTEST=1)
target_link_libraries(mems_documentary_real_language_selftest PRIVATE Qt5::Core Qt5::Sql)
if(MSVC)
    target_compile_options(mems_documentary_real_language_selftest PRIVATE /utf-8)
endif()

# Validate actual cumulative SIX-document, 797-page French MAJ release with
# identical C++ Windows installer, reader, image and SQLite schema.
add_executable(mems_documentary_real_fr_rave6_install_selftest
    tools/test_real_fr_rave6_cumulative_install.cpp
    database/MemsDocumentaryRepository.cpp database/MemsDocumentaryRepository.h
    database/MemsDocumentaryPackCatalog.cpp database/MemsDocumentaryPackCatalog.h
    database/MemsDocumentaryLocalInstaller.cpp database/MemsDocumentaryLocalInstaller.h
    database/MemsDocumentaryEncryptedPack.cpp database/MemsDocumentaryEncryptedPack.h)
target_compile_definitions(mems_documentary_real_fr_rave6_install_selftest PRIVATE
    MEMS_DOCUMENTARY_SELFTEST=1 MEMS_DOCUMENTARY_INSTALL_SELFTEST=1)
target_link_libraries(mems_documentary_real_fr_rave6_install_selftest PRIVATE
    Qt5::Core Qt5::Sql Qt5::Network)
if(WIN32)
    target_link_libraries(mems_documentary_real_fr_rave6_install_selftest PRIVATE bcrypt)
elseif(APPLE)
    target_link_libraries(mems_documentary_real_fr_rave6_install_selftest PRIVATE OpenSSL::Crypto)
endif()
if(MSVC)
    target_compile_options(mems_documentary_real_fr_rave6_install_selftest PRIVATE /utf-8)
endif()

# Real uploaded 371-page scanned RAVE: validate local encrypted installation
# and actual French OCR search (not merely synthetic PDF fixtures).
add_executable(mems_documentary_real_fr_ocr_install_selftest
    tools/test_real_fr_rave_ocr_install.cpp
    database/MemsDocumentaryRepository.cpp database/MemsDocumentaryRepository.h
    database/MemsDocumentaryPackCatalog.cpp database/MemsDocumentaryPackCatalog.h
    database/MemsDocumentaryLocalInstaller.cpp database/MemsDocumentaryLocalInstaller.h
    database/MemsDocumentaryEncryptedPack.cpp database/MemsDocumentaryEncryptedPack.h)
target_compile_definitions(mems_documentary_real_fr_ocr_install_selftest PRIVATE
    MEMS_DOCUMENTARY_SELFTEST=1 MEMS_DOCUMENTARY_INSTALL_SELFTEST=1)
target_link_libraries(mems_documentary_real_fr_ocr_install_selftest PRIVATE
    Qt5::Core Qt5::Sql Qt5::Network)
if(WIN32)
    target_link_libraries(mems_documentary_real_fr_ocr_install_selftest PRIVATE bcrypt)
elseif(APPLE)
    target_link_libraries(mems_documentary_real_fr_ocr_install_selftest PRIVATE OpenSSL::Crypto)
endif()
if(MSVC)
    target_compile_options(mems_documentary_real_fr_ocr_install_selftest PRIVATE /utf-8)
endif()

add_executable(mems_documentary_real_corpus_selftest
    database/MemsDocumentaryRealCorpusSelfTest.cpp
    database/MemsDocumentaryRepository.cpp database/MemsDocumentaryRepository.h
    database/MemsDocumentaryPackCatalog.cpp database/MemsDocumentaryPackCatalog.h)
target_compile_definitions(mems_documentary_real_corpus_selftest PRIVATE MEMS_DOCUMENTARY_SELFTEST=1)
target_link_libraries(mems_documentary_real_corpus_selftest PRIVATE Qt5::Core Qt5::Sql)
# Verify the manifest contract without network access, a live ECU or a
# published documentary pack. This executable cannot install any database.
add_executable(mems_documentary_update_selftest
    database/MemsDocumentaryPackCatalogSelfTest.cpp
    database/MemsDocumentaryPackCatalog.cpp database/MemsDocumentaryPackCatalog.h)
target_link_libraries(mems_documentary_update_selftest PRIVATE Qt5::Core)
add_dependencies(${PNAME} mems_documentary_update_selftest)
# Cross-language encrypted release pack decryption; native Windows CNG
# authenticated AES-GCM. No manufacturer content is linked into this test.
add_executable(mems_documentary_encrypted_selftest
    tools/test_documentary_encrypted_cpp.cpp
    database/MemsDocumentaryEncryptedPack.cpp
    database/MemsDocumentaryEncryptedPack.h)
target_link_libraries(mems_documentary_encrypted_selftest PRIVATE Qt5::Core Qt5::Network)
if(WIN32)
    target_link_libraries(mems_documentary_encrypted_selftest PRIVATE bcrypt)
elseif(APPLE)
    target_link_libraries(mems_documentary_encrypted_selftest PRIVATE OpenSSL::Crypto)
endif()
if(MSVC)
    target_compile_options(mems_documentary_encrypted_selftest PRIVATE /utf-8)
endif()
add_dependencies(${PNAME} mems_documentary_encrypted_selftest)
# Integration-level test: encrypted package installation uses the same
# production installer, SQL verification, backup and ZIP extraction.
add_executable(mems_documentary_encrypted_install_selftest
    tools/test_documentary_offline_installer.cpp
    database/MemsDocumentaryLocalInstaller.cpp database/MemsDocumentaryLocalInstaller.h
    database/MemsDocumentaryEncryptedPack.cpp database/MemsDocumentaryEncryptedPack.h
    database/MemsDocumentaryPackCatalog.cpp database/MemsDocumentaryPackCatalog.h)
target_link_libraries(mems_documentary_encrypted_install_selftest PRIVATE
    Qt5::Core Qt5::Sql Qt5::Network)
target_compile_definitions(mems_documentary_encrypted_install_selftest PRIVATE
    MEMS_DOCUMENTARY_INSTALL_SELFTEST=1)
if(WIN32)
    target_link_libraries(mems_documentary_encrypted_install_selftest PRIVATE bcrypt)
elseif(APPLE)
    target_link_libraries(mems_documentary_encrypted_install_selftest PRIVATE OpenSSL::Crypto)
endif()
if(MSVC)
    target_compile_options(mems_documentary_encrypted_install_selftest PRIVATE /utf-8)
endif()
add_dependencies(${PNAME} mems_documentary_encrypted_install_selftest)


# Preserve UTF-8 French text and accented SQLite search aliases on MSVC.
# The executable already uses /utf-8; both documentary tests must too.
if(MSVC)
    target_compile_options(mems_documentary_selftest PRIVATE /utf-8)
    target_compile_options(mems_documentary_native_intent_selftest PRIVATE /utf-8)
    target_compile_options(mems_documentary_real_corpus_selftest PRIVATE /utf-8)
    target_compile_options(mems_documentary_update_selftest PRIVATE /utf-8)
endif()
add_dependencies(${PNAME} mems_documentary_selftest)

add_executable(mems_search_selftest
    database/MemsSearchSelfTest.cpp
    database/MemsReferenceDatabase.cpp database/MemsReferenceDatabase.h
    database/MemsGlobalSearchIndex.cpp database/MemsGlobalSearchIndex.h)
target_link_libraries(mems_search_selftest PRIVATE Qt5::Core Qt5::Sql)
add_dependencies(${PNAME} mems_search_selftest)

# Native indexed MEMS result formatting: exercises the real source and locale
# selection without any ECU, database migration or late UI patch.
add_executable(mems_database_content_selftest
    database/MemsDatabaseContentSelfTest.cpp
    database/MemsDatabaseUniversalAccess.cpp
    database/MemsDatabaseUniversalAccess.h
    i18n.cpp i18n.h)
target_link_libraries(mems_database_content_selftest PRIVATE Qt5::Widgets)
add_dependencies(${PNAME} mems_database_content_selftest)

add_executable(injection_ram_log_selftest
    InjectionRamTestLoggerSelfTest.cpp
    injectionramtestlogger.cpp injectionramtestlogger.h ecucommunicationlog.cpp)
target_link_libraries(injection_ram_log_selftest PRIVATE Qt5::Widgets)
add_dependencies(${PNAME} injection_ram_log_selftest)

# A portable, isolated regression test for fresh install and upgrade when
# the executable directory (Program Files) is not writable.
add_executable(database_storage_selftest
    database/DatabaseManagerStorageSelfTest.cpp
    database/DatabaseManager.cpp database/DatabaseManager.h)
target_link_libraries(database_storage_selftest PRIVATE Qt5::Core Qt5::Sql)

add_executable(expert_runtime_selftest
    expert/ExpertRuntimeDatabaseSelfTest.cpp
    expert/ExpertRuntimeDatabase.cpp expert/ExpertRuntimeDatabase.h)
target_link_libraries(expert_runtime_selftest PRIVATE Qt5::Core Qt5::Sql)
add_dependencies(${PNAME} expert_runtime_selftest)

if(WIN32)
    target_sources(${PNAME} PRIVATE ${CMAKE_SOURCE_DIR}/appicon.rc)
    target_link_libraries(${PNAME} PRIVATE ole32 shell32 uuid)

    add_executable(ecu_mems_uninstaller WIN32
        uninstaller.cpp i18n.cpp i18n.h appicon.rc "${SESSION_I18N_QRC}")
    target_link_libraries(ecu_mems_uninstaller PRIVATE Qt5::Widgets)
endif()

add_custom_command(TARGET ${PNAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${PNAME}>/translations"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/translations/fr" "$<TARGET_FILE_DIR:${PNAME}>/translations/fr"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/translations/en" "$<TARGET_FILE_DIR:${PNAME}>/translations/en"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/translations/es" "$<TARGET_FILE_DIR:${PNAME}>/translations/es"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/translations/it" "$<TARGET_FILE_DIR:${PNAME}>/translations/it"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/translations/pt" "$<TARGET_FILE_DIR:${PNAME}>/translations/pt"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/translations/de" "$<TARGET_FILE_DIR:${PNAME}>/translations/de"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/translations/nl" "$<TARGET_FILE_DIR:${PNAME}>/translations/nl"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/translations/ja" "$<TARGET_FILE_DIR:${PNAME}>/translations/ja"
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${PNAME}>/database"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/database/reference" "$<TARGET_FILE_DIR:${PNAME}>/database/reference"
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${PNAME}>/ai"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/ai" "$<TARGET_FILE_DIR:${PNAME}>/ai")

option(MEMS_RUN_REFERENCE_SELFTEST_POST_BUILD "Run the heavyweight full reference search self-test after the application build" ON)
if(MEMS_RUN_REFERENCE_SELFTEST_POST_BUILD)
    add_custom_command(TARGET ${PNAME} POST_BUILD
        COMMAND "$<TARGET_FILE:mems_search_selftest>")
endif()
if(MSVC)
    add_compile_definitions(_HAS_STD_BYTE=0)
    target_compile_options(${PNAME} PRIVATE /permissive /utf-8)
    target_compile_options(ia_response_selftest PRIVATE /utf-8)
    target_compile_options(ia_mems_diagram_selftest PRIVATE /utf-8)
    target_compile_options(mems_database_content_selftest PRIVATE /utf-8)
    target_compile_options(injection_ram_log_selftest PRIVATE /utf-8)
    if(TARGET local_ai_onnx_selftest)
        target_compile_options(local_ai_onnx_selftest PRIVATE /permissive /utf-8)
    endif()
endif()
if(WIN32)
    message(STATUS "Plateforme Windows détectée (MSVC / MinGW).")
    if(MSVC)
        set_target_properties(${PNAME} PROPERTIES WIN32_EXECUTABLE TRUE)
    elseif(MINGW)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -mwindows")
    endif()

    if(MEMS_USE_BUNDLED_LIBROSCO_X64)
        message(STATUS "Using source-controlled bundled librosco target")
        target_link_libraries(${PNAME} PRIVATE rosco Qt5::Widgets Qt5::SerialPort Qt5::Charts Qt5::Sql Qt5::Network)
        add_dependencies(${PNAME} rosco)
    else()
        find_library(LIBROSCO_DLL rosco)
        if(LIBROSCO_DLL)
            message(STATUS "Bibliothèque rosco trouvée : ${LIBROSCO_DLL}")
            target_link_libraries(${PNAME} PRIVATE ${LIBROSCO_DLL} Qt5::Widgets Qt5::SerialPort Qt5::Charts Qt5::Sql Qt5::Network)
        else()
            message(STATUS "Bibliothèque rosco non trouvée.")
            target_link_libraries(${PNAME} PRIVATE Qt5::Widgets Qt5::SerialPort Qt5::Charts Qt5::Sql Qt5::Network)
        endif()
    endif()
elseif(APPLE)
    message(STATUS "macOS native Intel bundle")
    target_link_libraries(${PNAME} PRIVATE rosco_macos Qt5::Widgets Qt5::SerialPort Qt5::Charts Qt5::Sql Qt5::Network)
    install(TARGETS ${PNAME} BUNDLE DESTINATION .)
else()
    message(STATUS "Environnement Linux/Unix détecté.")
    target_link_libraries(${PNAME} PRIVATE rosco Qt5::Widgets Qt5::SerialPort Qt5::Network)
    set(CMAKE_SKIP_RPATH TRUE)
    set(CMAKE_INSTALL_PREFIX "/usr")
    set(EXE_FILE "${CMAKE_CURRENT_BINARY_DIR}/${PNAME}")
    install(FILES ${EXE_FILE} DESTINATION "bin" PERMISSIONS OWNER_READ OWNER_EXECUTE OWNER_WRITE GROUP_READ OWNER_EXECUTE GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
    install(DIRECTORY DESTINATION "share/doc/${PNAME}" DIRECTORY_PERMISSIONS OWNER_READ OWNER_EXECUTE OWNER_WRITE GROUP_READ OWNER_EXECUTE GROUP_EXECUTE WORLD_READ GROUP_EXECUTE)
    install(FILES "${CMAKE_SOURCE_DIR}/README" "${CMAKE_SOURCE_DIR}/LICENSE" DESTINATION "share/doc/${PNAME}" PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)
    if("${CMAKE_SYSTEM_PROCESSOR}" STREQUAL "x86_64")
        set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE amd64)
    elseif("${CMAKE_SYSTEM_PROCESSOR}" STREQUAL "i686")
        set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE i386)
    endif()
    set(CPACK_GENERATOR "DEB")
    set(CPACK_PACKAGE_NAME ${PROJECT_NAME})
    set(CPACK_PACKAGE_VERSION_MAJOR ${VER_MAJOR})
    set(CPACK_PACKAGE_VERSION_MINOR ${VER_MINOR})
    set(CPACK_PACKAGE_VERSION_PATCH ${VER_PATCH})
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Colin Bourassa [colin.bourassa@gmail.com]")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "ECU diagnostic manager for Rover MEMS")
    set(CPACK_DEBIAN_PACKAGE_SECTION "Science")
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libc6 (>= 2.13), libstdc++6 (>= 4.6.3), libqt5core5a (>= 5.0.2), libqt5gui5 (>= 5.0.2), libqt5widgets5 (>= 5.0.2)")
    set(CPACK_PACKAGE_FILE_NAME "${PROJECT_NAME}-${VER_MAJOR}.${VER_MINOR}.${VER_PATCH}-${CMAKE_SYSTEM_NAME}-${CPACK_DEBIAN_PACKAGE_ARCHITECTURE}")
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")
    set(CPACK_RESOURCE_FILE_README "${CMAKE_SOURCE_DIR}/README")
    include(CPack)
endif()
