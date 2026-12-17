cmake_minimum_required(VERSION 3.22...3.31)

# Read plugin metadata from buildspec.json (obs-plugintemplate convention)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/buildspec.json" _buildspec_json)
string(JSON TALKTURE_PLUGIN_NAME GET "${_buildspec_json}" name)
string(JSON TALKTURE_PLUGIN_VERSION GET "${_buildspec_json}" version)

project(
    ${TALKTURE_PLUGIN_NAME}
    VERSION ${TALKTURE_PLUGIN_VERSION}
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(TALKTURE_BUILD_PLUGIN "Build the OBS Studio plugin module" ON)
option(TALKTURE_BUILD_TESTS "Build Catch2 unit tests" ON)
option(TALKTURE_ENABLE_ASAN "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

# Helper function for consistent compiler warnings & optional sanitizers
function(talkture_apply_compile_options target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive-)
        target_compile_definitions(${target_name} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
        if(TALKTURE_ENABLE_ASAN)
            target_compile_options(
                ${target_name}
                PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer
            )
            target_link_options(${target_name} PRIVATE -fsanitize=address,undefined)
        endif()
    endif()
endfunction()

# ---------------------------------------------------------------------------
# Pure C++17 Core Library (AvatarFSM — no OBS runtime dependency)
# ---------------------------------------------------------------------------
set(TALKTURE_CORE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/avatar-fsm.cpp")
if(EXISTS "${TALKTURE_CORE_SOURCES}")
    add_library(talkture-core STATIC "${TALKTURE_CORE_SOURCES}")
    target_include_directories(talkture-core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
    set_target_properties(talkture-core PROPERTIES POSITION_INDEPENDENT_CODE ON)
    talkture_apply_compile_options(talkture-core)
else()
    message(STATUS "TalkTure: src/avatar-fsm.cpp not present yet; skipping talkture-core target.")
endif()

# ---------------------------------------------------------------------------
# OBS Studio Plugin Module
# ---------------------------------------------------------------------------
if(TALKTURE_BUILD_PLUGIN)
    find_package(libobs REQUIRED)

    set(TALKTURE_PLUGIN_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/src/plugin-main.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/talkture-source.cpp"
    )

    set(_have_plugin_sources TRUE)
    foreach(_src IN LISTS TALKTURE_PLUGIN_SOURCES)
        if(NOT EXISTS "${_src}")
            set(_have_plugin_sources FALSE)
        endif()
    endforeach()

    if(_have_plugin_sources)
        add_library(${PROJECT_NAME} MODULE ${TALKTURE_PLUGIN_SOURCES})
        target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
        target_link_libraries(${PROJECT_NAME} PRIVATE OBS::libobs)

        if(TARGET talkture-core)
            target_link_libraries(${PROJECT_NAME} PRIVATE talkture-core)
        endif()

        talkture_apply_compile_options(${PROJECT_NAME})

        set_target_properties(
            ${PROJECT_NAME}
            PROPERTIES
                PREFIX ""
                CXX_VISIBILITY_PRESET hidden
                VISIBILITY_INLINES_HIDDEN ON
        )

        # Install rules (Linux Tier 1, Windows Tier 2, macOS Tier 3)
        include(GNUInstallDirs)
        if(UNIX AND NOT APPLE)
            install(
                TARGETS ${PROJECT_NAME}
                LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}/obs-plugins"
            )
            if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/data")
                install(
                    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/data/"
                    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/obs/obs-plugins/${PROJECT_NAME}"
                )
            endif()
        elseif(WIN32)
            install(
                TARGETS ${PROJECT_NAME}
                RUNTIME DESTINATION "obs-plugins/64bit"
                LIBRARY DESTINATION "obs-plugins/64bit"
            )
            if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/data")
                install(
                    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/data/"
                    DESTINATION "data/obs-plugins/${PROJECT_NAME}"
                )
            endif()
        elseif(APPLE)
            string(JSON TALKTURE_MACOS_BUNDLE_ID GET "${_buildspec_json}" platformConfig macos bundleId)
            file(GLOB TALKTURE_LOCALE_FILES "${CMAKE_CURRENT_SOURCE_DIR}/data/locale/*.ini")
            if(TALKTURE_LOCALE_FILES)
                target_sources(${PROJECT_NAME} PRIVATE ${TALKTURE_LOCALE_FILES})
                set_source_files_properties(
                    ${TALKTURE_LOCALE_FILES}
                    PROPERTIES MACOSX_PACKAGE_LOCATION "Resources/locale"
                )
            endif()
            set_target_properties(
                ${PROJECT_NAME}
                PROPERTIES
                    BUNDLE TRUE
                    BUNDLE_EXTENSION "plugin"
                    MACOSX_BUNDLE_BUNDLE_NAME "${PROJECT_NAME}"
                    MACOSX_BUNDLE_GUI_IDENTIFIER "${TALKTURE_MACOS_BUNDLE_ID}"
                    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
                    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
                    XCODE_ATTRIBUTE_ENABLE_HARDENED_RUNTIME YES
                    BUILD_RPATH "@executable_path/../Frameworks"
                    INSTALL_RPATH "@executable_path/../Frameworks"
            )
            install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION "Library/Application Support/obs-studio/plugins")
        endif()
    else()
        message(STATUS "TalkTure: plugin sources not present yet; libobs resolved (${libobs_DIR}).")
    endif()
endif()

# ---------------------------------------------------------------------------
# Catch2 v3 Unit Tests (CTest)
# ---------------------------------------------------------------------------
if(TALKTURE_BUILD_TESTS)
    include(CTest)
    set(TALKTURE_TEST_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/tests/test-avatar-fsm.cpp")
    if(EXISTS "${TALKTURE_TEST_SOURCES}" AND TARGET talkture-core)
        find_package(Catch2 3 QUIET)
        if(NOT Catch2_FOUND)
            include(FetchContent)
            FetchContent_Declare(
                Catch2
                GIT_REPOSITORY https://github.com/catchorg/Catch2.git
                GIT_TAG v3.7.1
            )
            FetchContent_MakeAvailable(Catch2)
        endif()

        add_executable(talkture-tests "${TALKTURE_TEST_SOURCES}")
        target_link_libraries(talkture-tests PRIVATE talkture-core Catch2::Catch2WithMain)
        talkture_apply_compile_options(talkture-tests)

        include(Catch)
        catch_discover_tests(talkture-tests)
    else()
        message(STATUS "TalkTure: tests/test-avatar-fsm.cpp not present yet; skipping talkture-tests target.")
    endif()
endif()
