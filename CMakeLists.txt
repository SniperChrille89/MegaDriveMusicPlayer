cmake_minimum_required(VERSION 3.20)
project(MegaDriveAudio LANGUAGES C CXX)

include(CTest)
add_library(mda_audio_bus STATIC src/hardware/audio_bus.cpp src/hardware/vgm_trace.cpp)
target_compile_features(mda_audio_bus PUBLIC cxx_std_17)
target_include_directories(mda_audio_bus PUBLIC src)
if(BUILD_TESTING)
    add_executable(mda_test_bus tests/test_bus.cpp)
    target_link_libraries(mda_test_bus PRIVATE mda_audio_bus)
    add_test(NAME sound_bus COMMAND mda_test_bus)
    add_executable(mda_test_rom_banking tests/test_rom_banking.cpp)
    target_link_libraries(mda_test_rom_banking PRIVATE mda_audio_bus)
    add_test(NAME rom_banking COMMAND mda_test_rom_banking)
    add_executable(mda_test_vgm_trace tests/test_vgm_trace.cpp)
    target_link_libraries(mda_test_vgm_trace PRIVATE mda_audio_bus)
    add_test(NAME cycle_trace_to_vgm COMMAND mda_test_vgm_trace)
endif()

add_library(mda_sonic_driver_image STATIC src/hardware/sonic_driver_image.cpp)
target_include_directories(mda_sonic_driver_image PUBLIC src)
target_compile_features(mda_sonic_driver_image PUBLIC cxx_std_17)
if(BUILD_TESTING)
    add_executable(mda_test_sonic_driver_image tests/test_sonic_driver_image.cpp)
    target_link_libraries(mda_test_sonic_driver_image PRIVATE mda_sonic_driver_image)
    add_test(NAME sonic3k_bootstrap_extraction COMMAND mda_test_sonic_driver_image)
    add_executable(mda_test_sonic2_bootstrap tests/test_sonic2_bootstrap.cpp)
    target_link_libraries(mda_test_sonic2_bootstrap PRIVATE mda_sonic_driver_image)
    add_test(NAME sonic2_saxman_bootstrap COMMAND mda_test_sonic2_bootstrap)
    add_executable(mda_test_sonic3_bootstrap tests/test_sonic3_bootstrap.cpp)
    target_link_libraries(mda_test_sonic3_bootstrap PRIVATE mda_sonic_driver_image)
    add_test(NAME sonic3_standalone_bootstrap COMMAND mda_test_sonic3_bootstrap)
endif()

add_executable(mda_test_real_sonic_driver tests/test_real_sonic_driver.cpp)
target_link_libraries(mda_test_real_sonic_driver PRIVATE mda_sonic_driver_image)
add_executable(mda_s3_rom_scan tools/sonic3_rom_scan.cpp)
target_link_libraries(mda_s3_rom_scan PRIVATE mda_sonic_driver_image)
target_compile_features(mda_s3_rom_scan PRIVATE cxx_std_17)
add_executable(mda_s3k_rom_scan tools/sonic3k_rom_scan.cpp)
target_link_libraries(mda_s3k_rom_scan PRIVATE mda_sonic_driver_image)
target_compile_features(mda_s3k_rom_scan PRIVATE cxx_std_17)

# Portable VGM/WAV renderer shared by the diagnostic Z80 pathway and standalone tests.
add_library(mda_wav_render STATIC src/hardware/wav_render.cpp src/engine.cpp src/ym3438.c)
target_include_directories(mda_wav_render PUBLIC src)
target_compile_features(mda_wav_render PUBLIC cxx_std_17)
# v0.82: preserve the *proven* /Od RelWithDebInfo configuration for
# Musashi and the native direct-init smoke test. Optimize the standalone
# audio renderer instead of changing every translation unit in the app.
if(MSVC)
    target_compile_options(mda_wav_render PRIVATE "$<$<CONFIG:RelWithDebInfo>:/O2>")
endif()

add_executable(mda_vgm_to_wav tools/vgm_to_wav.cpp)
target_link_libraries(mda_vgm_to_wav PRIVATE mda_wav_render)

if(BUILD_TESTING)
    add_executable(mda_test_sonic1_dac_bootstrap tests/test_sonic1_dac_bootstrap.cpp)
    target_link_libraries(mda_test_sonic1_dac_bootstrap PRIVATE mda_sonic_driver_image)
    add_test(NAME sonic1_original_rom_z80_dac_bootstrap
             COMMAND mda_test_sonic1_dac_bootstrap)
endif()

add_library(mda_sonic1_68k_map STATIC src/hardware/sonic1_memory_map.cpp)
target_include_directories(mda_sonic1_68k_map PUBLIC src)
target_link_libraries(mda_sonic1_68k_map PUBLIC mda_audio_bus)

add_library(mda_rom_catalog STATIC src/hardware/rom_catalog.cpp src/hardware/sonic1_driver_probe.cpp src/hardware/sonic1_sound_entry.cpp)
target_include_directories(mda_rom_catalog PUBLIC src)
target_compile_features(mda_rom_catalog PUBLIC cxx_std_17)
if(BUILD_TESTING)
    add_executable(mda_test_rom_catalog tests/test_rom_catalog.cpp)
    target_link_libraries(mda_test_rom_catalog PRIVATE mda_rom_catalog)
    add_test(NAME rom_catalog COMMAND mda_test_rom_catalog)
    add_executable(mda_sonic1_inspect tests/sonic1_rom_inspect.cpp)
    target_link_libraries(mda_sonic1_inspect PRIVATE mda_rom_catalog)
    add_executable(mda_test_sonic1_entry tests/test_sonic1_sound_entry.cpp)
    target_link_libraries(mda_test_sonic1_entry PRIVATE mda_rom_catalog)
    add_test(NAME sonic1_68000_update_music_opcode_signature COMMAND mda_test_sonic1_entry)
    add_executable(mda_test_sonic1_probe tests/test_sonic1_probe.cpp)
    target_link_libraries(mda_test_sonic1_probe PRIVATE mda_rom_catalog)
    add_test(NAME sonic1_68k_smps_catalog_probe COMMAND mda_test_sonic1_probe)
    add_executable(mda_test_sonic1_frame_clock tests/test_sonic1_frame_clock.cpp)
    target_include_directories(mda_test_sonic1_frame_clock PRIVATE src)
    add_test(NAME sonic1_native_uncompensated_pal_clock COMMAND mda_test_sonic1_frame_clock)
    add_executable(mda_test_sonic1_memory tests/test_sonic1_memory_map.cpp)
    target_link_libraries(mda_test_sonic1_memory PRIVATE mda_sonic1_68k_map)
    add_test(NAME sonic1_68k_memory_and_sound_ports COMMAND mda_test_sonic1_memory)
    add_executable(mda_test_sonic2_fade_clock tests/test_sonic2_fade_clock.cpp)
    target_include_directories(mda_test_sonic2_fade_clock PRIVATE src)
    add_test(NAME sonic2_original_z80_fade_clock COMMAND mda_test_sonic2_fade_clock)
    add_executable(mda_test_region_epoch tests/test_region_epoch.cpp)
    target_compile_features(mda_test_region_epoch PRIVATE cxx_std_17)
    add_test(NAME seamless_region_epoch COMMAND mda_test_region_epoch)
    add_executable(mda_test_stereo_mono tests/test_stereo_mono.cpp)
    target_include_directories(mda_test_stereo_mono PRIVATE src)
    add_test(NAME stereo_mono COMMAND mda_test_stereo_mono)
endif()

# Read ROM-derived track commands independently of the Windows audio GUI.
add_executable(mda_sonic_music_scan tools/sonic_music_scan.cpp)
target_link_libraries(mda_sonic_music_scan PRIVATE mda_rom_catalog)
target_compile_features(mda_sonic_music_scan PRIVATE cxx_std_17)

add_executable(mda_rom_probe tools/rom_probe.cpp)
target_link_libraries(mda_rom_probe PRIVATE mda_audio_bus)
target_compile_features(mda_rom_probe PRIVATE cxx_std_17)

# Optional, real Z80 execution module. Requires GitHub access at CMake configure time.
# Kept OUT of the Windows GUI for now; driver-specific Sonic RAM/interrupts are unfinished.
option(MDA_ENABLE_Z80 "Build standalone Z80 driver integration and test" OFF)
if(MDA_ENABLE_Z80)
    include(FetchContent)
    FetchContent_Declare(superzazu_z80 GIT_REPOSITORY https://github.com/superzazu/z80.git GIT_TAG master GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(superzazu_z80)
    add_library(mda_z80 STATIC src/hardware/z80_driver.cpp ${superzazu_z80_SOURCE_DIR}/z80.c)
    target_include_directories(mda_z80 PUBLIC src/hardware ${superzazu_z80_SOURCE_DIR} src)
    target_link_libraries(mda_z80 PUBLIC mda_audio_bus)
    add_library(mda_rom_audio STATIC src/hardware/rom_audio.cpp)
    add_library(mda_stem_export STATIC src/hardware/stem_export.cpp)
    target_include_directories(mda_stem_export PUBLIC src)
    target_link_libraries(mda_stem_export PUBLIC mda_rom_audio mda_wav_render)
    target_compile_features(mda_stem_export PRIVATE cxx_std_17)
    # Stem mixing / file generation is CPU-intensive and isolated from
    # Musashi's sensitive init/dispatch code.
    if(MSVC)
        target_compile_options(mda_stem_export PRIVATE "$<$<CONFIG:RelWithDebInfo>:/O2>")
        target_compile_options(mda_z80 PRIVATE "$<$<CONFIG:RelWithDebInfo>:/O2>")
        target_compile_options(mda_rom_audio PRIVATE "$<$<CONFIG:RelWithDebInfo>:/O2>")
    endif()
    target_include_directories(mda_rom_audio PUBLIC src)
    target_link_libraries(mda_rom_audio PUBLIC mda_z80 mda_sonic_driver_image mda_rom_catalog)
    target_compile_features(mda_rom_audio PRIVATE cxx_std_17)
    add_executable(mda_s3_z80_probe tools/sonic3_z80_probe.cpp)
target_link_libraries(mda_s3_z80_probe PRIVATE mda_z80 mda_sonic_driver_image mda_wav_render)
target_compile_features(mda_s3_z80_probe PRIVATE cxx_std_17)
add_executable(mda_s3k_z80_probe tools/sonic3k_z80_probe.cpp)
    target_link_libraries(mda_s3k_z80_probe PRIVATE mda_z80 mda_sonic_driver_image mda_wav_render)
    target_compile_features(mda_s3k_z80_probe PRIVATE cxx_std_17)
    if(BUILD_TESTING)
        add_executable(mda_test_stem_export tests/test_stem_export.cpp)
        target_link_libraries(mda_test_stem_export PRIVATE mda_stem_export)
        add_test(NAME stem_export_same_session_7_wavs COMMAND mda_test_stem_export)
        add_executable(mda_test_z80 tests/test_z80_driver.cpp)
        target_link_libraries(mda_test_z80 PRIVATE mda_z80)
        add_test(NAME z80_port_writes COMMAND mda_test_z80)
        add_executable(mda_z80_generate_vgm tests/z80_generate_vgm.cpp)
        target_link_libraries(mda_z80_generate_vgm PRIVATE mda_z80)
        add_test(NAME real_z80_to_vgm COMMAND mda_z80_generate_vgm ${CMAKE_CURRENT_BINARY_DIR}/Z80_CPU_Demo.vgm)
    endif()
endif()

# Optional 68000 integration. Requires Musashi code-generator and GitHub access.
# This bridge is experimental, and is not yet enabled in the Windows GUI.
option(MDA_ENABLE_M68K "Build Musashi CPU bridge (experimental)" OFF)
if(MDA_ENABLE_M68K)
    include(FetchContent)
    FetchContent_Declare(musashi_upstream GIT_REPOSITORY https://github.com/kstenerud/Musashi.git GIT_TAG 313ebf1bd9f4d0d93341eb5ce21fd8a119e9dbdd)
    FetchContent_MakeAvailable(musashi_upstream)
    add_executable(mda_m68kmake ${musashi_upstream_SOURCE_DIR}/m68kmake.c)
    set(MDA_MUSASHI_GEN ${CMAKE_CURRENT_BINARY_DIR}/musashi_generated)
    file(MAKE_DIRECTORY ${MDA_MUSASHI_GEN})
    add_custom_command(
        OUTPUT ${MDA_MUSASHI_GEN}/m68kops.c ${MDA_MUSASHI_GEN}/m68kops.h
        COMMAND $<TARGET_FILE:mda_m68kmake> ${MDA_MUSASHI_GEN} ${musashi_upstream_SOURCE_DIR}/m68k_in.c
        DEPENDS mda_m68kmake ${musashi_upstream_SOURCE_DIR}/m68k_in.c
        VERBATIM
    )
    add_library(mda_m68k STATIC src/hardware/m68k_driver.cpp
        ${musashi_upstream_SOURCE_DIR}/m68kcpu.c
        ${musashi_upstream_SOURCE_DIR}/softfloat/softfloat.c
        ${MDA_MUSASHI_GEN}/m68kops.c)
    target_include_directories(mda_m68k PUBLIC src ${musashi_upstream_SOURCE_DIR} ${MDA_MUSASHI_GEN})
    # The instruction hook must be compiled into Musashi itself, not just
    # registered in the C++ wrapper, or the trampoline return is never caught.
    target_compile_definitions(mda_m68k PRIVATE M68K_INSTRUCTION_HOOK=1)
    # v0.73: Native RelWithDebInfo /Od smoke test successfully initialized
    # Musashi, while the otherwise identical Release /O2 direct-init test
    # faults inside m68k_init(). Keep the app optimized, but compile only
    # the 68000 integration/static library without MSVC optimization until
    # the underlying optimization-sensitive defect has been isolated.
    # /Od is appended after MSVC's configuration /O2, so it takes precedence.
    if(MSVC)
        target_compile_options(mda_m68k PRIVATE "$<$<OR:$<CONFIG:Release>,$<CONFIG:RelWithDebInfo>>:/Od>")
    endif()
    target_link_libraries(mda_m68k PUBLIC mda_sonic1_68k_map)
    # C-only smoke test of upstream m68k_init, before our Sonic 1 wrapper is
    # constructed.  If this test fails too, the problem lies in the Musashi
    # core/generator/build configuration rather than ROM memory mapping.
    if(BUILD_TESTING)
        add_executable(mda_test_musashi_core_direct tests/test_musashi_core_direct.c)
        target_link_libraries(mda_test_musashi_core_direct PRIVATE mda_m68k)
        set_target_properties(mda_test_musashi_core_direct PROPERTIES LINKER_LANGUAGE CXX)
        if(MSVC)
            # Hypothesis test: Windows' default 1 MiB main thread stack may be insufficient.
            target_link_options(mda_test_musashi_core_direct PRIVATE "/STACK:16777216" "/DEBUG:FULL" "/INCREMENTAL:NO")
            target_compile_options(mda_test_musashi_core_direct PRIVATE /Zi)
            target_link_libraries(mda_test_musashi_core_direct PRIVATE dbghelp)
        endif()
        add_test(NAME sonic1_musashi_core_direct_init COMMAND mda_test_musashi_core_direct)
    endif()
    if(BUILD_TESTING)
        add_executable(mda_test_sonic1_68k_cpu_startup tests/test_sonic1_68k_cpu_startup.cpp)
        target_link_libraries(mda_test_sonic1_68k_cpu_startup PRIVATE mda_m68k mda_audio_bus)
        add_test(NAME sonic1_real_musashi_init_reset_and_rts COMMAND mda_test_sonic1_68k_cpu_startup)
        add_executable(mda_test_sonic1_68k_dac_branch tests/test_sonic1_68k_dac_branch.cpp)
        target_link_libraries(mda_test_sonic1_68k_dac_branch PRIVATE mda_m68k mda_audio_bus)
        add_test(NAME sonic1_68k_dac_ready_branch_ret COMMAND mda_test_sonic1_68k_dac_branch)
        if(MSVC)
            target_link_options(mda_test_sonic1_68k_dac_branch PRIVATE "/STACK:16777216")
        endif()
        set_tests_properties(sonic1_real_musashi_init_reset_and_rts PROPERTIES ENVIRONMENT "MDA_SONIC1_TRACE=1")
    endif()
    # Musashi constructs a large opcode dispatch table during m68k_init().
    # The direct test with a 16 MiB stack reaches the end of initialization
    # on Windows; apply the same reserve to every 68000-consuming executable.
    # A linker reserve affects the default stack for threads created by the EXE.
    if(MSVC)
        target_link_options(mda_test_sonic1_68k_cpu_startup PRIVATE "/STACK:16777216")
    endif()
    add_executable(mda_sonic1_68k_live_probe tools/sonic1_68k_live_probe.cpp)
    target_link_libraries(mda_sonic1_68k_live_probe PRIVATE mda_m68k mda_rom_catalog mda_audio_bus mda_wav_render)
    if(MSVC)
        target_link_options(mda_sonic1_68k_live_probe PRIVATE "/STACK:16777216")
    endif()
    # Sonic 1 runs in its OWN parallel execution library. It does not add
    # Motorola 68000 dependencies to the proven Sonic 2/3 Z80 engine.
    if(MDA_ENABLE_Z80)
        add_library(mda_sonic1_engine STATIC src/hardware/sonic1_music_stream.cpp)
        target_include_directories(mda_sonic1_engine PUBLIC src)
        target_compile_features(mda_sonic1_engine PUBLIC cxx_std_17)
        target_link_libraries(mda_sonic1_engine PUBLIC mda_m68k mda_rom_catalog mda_audio_bus mda_z80 mda_sonic_driver_image)
    endif()
endif()

# Shared ROM engine selector: UI does not know which CPU runs a song.
# Only compiled when Z80 audio support exists; Sonic 1 is optional at link time.
if(MDA_ENABLE_Z80)
    add_library(mda_rom_engine_selector STATIC src/hardware/rom_engine_selector.cpp)
    target_include_directories(mda_rom_engine_selector PUBLIC src)
    target_compile_features(mda_rom_engine_selector PUBLIC cxx_std_17)
    target_link_libraries(mda_rom_engine_selector PUBLIC mda_rom_audio mda_rom_catalog)
    if(MDA_ENABLE_M68K)
        target_compile_definitions(mda_rom_engine_selector PRIVATE MDA_SONIC1_ENGINE_AVAILABLE=1)
        target_link_libraries(mda_rom_engine_selector PUBLIC mda_sonic1_engine)
    endif()
    target_link_libraries(mda_stem_export PUBLIC mda_rom_engine_selector)
    if(BUILD_TESTING)
        add_executable(mda_test_rom_engine_selector tests/test_rom_engine_selector.cpp)
        target_link_libraries(mda_test_rom_engine_selector PRIVATE mda_rom_engine_selector)
        if(MSVC AND MDA_ENABLE_M68K)
            target_link_options(mda_test_rom_engine_selector PRIVATE "/STACK:16777216")
        endif()
        add_test(NAME sonic_rom_dispatch_68000_vs_z80 COMMAND mda_test_rom_engine_selector)
    endif()
endif()

# Regression: a sustained PSG note must fade for four seconds, not mute at time zero.
if(BUILD_TESTING)
    add_executable(mda_test_stem_partition tests/test_stem_partition.cpp)
    target_link_libraries(mda_test_stem_partition PRIVATE mda_wav_render)
    add_test(NAME seven_stems_sum_to_reference_mix COMMAND mda_test_stem_partition)
endif()

if(BUILD_TESTING)
    add_executable(mda_test_rom_stream_append tests/test_stream_append.cpp)
    target_link_libraries(mda_test_rom_stream_append PRIVATE mda_wav_render)
    add_test(NAME rom_stream_append_without_audio_reset COMMAND mda_test_rom_stream_append)
    add_executable(mda_test_short_frame_stream tests/test_short_frame_stream.cpp)
    target_link_libraries(mda_test_short_frame_stream PRIVATE mda_wav_render)
    add_test(NAME 20ms_rom_frame_append_without_reset COMMAND mda_test_short_frame_stream)
    add_executable(mda_test_fade_all_channels tests/test_fade_all_channels.cpp)
    target_link_libraries(mda_test_fade_all_channels PRIVATE mda_wav_render)
    add_test(NAME all_channel_four_second_fade COMMAND mda_test_fade_all_channels)
endif()

if(BUILD_TESTING)
    add_executable(mda_test_fade_transition tests/test_fade_transition.cpp)
    target_include_directories(mda_test_fade_transition PRIVATE src)
    target_compile_features(mda_test_fade_transition PRIVATE cxx_std_17)
    add_test(NAME original_z80_seamless_transition_condition COMMAND mda_test_fade_transition)
endif()

if(BUILD_TESTING)
    add_executable(mda_test_original_fade_clock tests/test_original_fade_clock.cpp)
    target_include_directories(mda_test_original_fade_clock PRIVATE src)
    target_compile_features(mda_test_original_fade_clock PRIVATE cxx_std_17)
    add_test(NAME original_40_step_fade_3s_5s_steady_after_loops COMMAND mda_test_original_fade_clock)
endif()

if(BUILD_TESTING)
    add_executable(mda_test_stem_fade_schedule tests/test_stem_fade_schedule.cpp)
    target_include_directories(mda_test_stem_fade_schedule PRIVATE src)
    target_compile_features(mda_test_stem_fade_schedule PRIVATE cxx_std_17)
    add_test(NAME wav_stem_fade_end_timing COMMAND mda_test_stem_fade_schedule)
endif()

# Playback output trim is deliberately separate from offline WAV/stem gain.
if(BUILD_TESTING)
    add_executable(mda_test_playback_gain tests/test_playback_gain.cpp)
    target_link_libraries(mda_test_playback_gain PRIVATE mda_wav_render)
    add_test(NAME playback_plus_3db_preserves_stems COMMAND mda_test_playback_gain)
endif()

# v0.84 – Per-channel trims must leave the calibrated 100% reference untouched.
if(BUILD_TESTING)
  add_executable(mda_test_relative_channel_mix tests/test_channel_relative_gain.cpp)
  target_link_libraries(mda_test_relative_channel_mix PRIVATE mda_wav_render)
  add_test(NAME channel_mix_100pct_reference_and_psg_mute COMMAND mda_test_relative_channel_mix)
endif()

add_executable(mda_test_sfx_dispatch tests/test_sfx_dispatch.cpp)
target_include_directories(mda_test_sfx_dispatch PRIVATE src)
target_compile_features(mda_test_sfx_dispatch PRIVATE cxx_std_17)
add_test(NAME sfx_command_catalog_safety COMMAND mda_test_sfx_dispatch)

if(NOT WIN32)
    message(STATUS "Non-Windows host: building portable CPU/bus tests only")
    return()
endif()

add_executable(MegaDriveAudio WIN32
    src/player.cpp
    src/engine.cpp
    src/ym3438.c
)
target_compile_features(MegaDriveAudio PRIVATE cxx_std_17)
# The GUI's 68000-facing player.cpp remains /Od, while its self-contained
# YM2612 synthesis and PCM mixer translation units regain optimization.
if(MSVC)
    set_source_files_properties(src/ym3438.c src/engine.cpp PROPERTIES
        COMPILE_OPTIONS "$<$<CONFIG:RelWithDebInfo>:/O2>")
endif()

if(MSVC AND MDA_ENABLE_M68K)
    # Avoid Windows default 1 MiB stack when constructing the opcode table.
    target_link_options(MegaDriveAudio PRIVATE "/STACK:16777216")
endif()
target_include_directories(MegaDriveAudio PRIVATE src)
target_compile_definitions(MegaDriveAudio PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
# MegaDriveAudio must exist before attaching compile definitions.
# Keep Sonic 1 enabled only when both processor backends are available.
if(MDA_ENABLE_Z80 AND MDA_ENABLE_M68K)
    target_compile_definitions(MegaDriveAudio PRIVATE MDA_SONIC1_AUDIO_ENABLED=1)
endif()
target_link_libraries(MegaDriveAudio PRIVATE mda_rom_catalog mda_sonic_driver_image winmm comdlg32 comctl32 user32 gdi32 shell32)
if(MDA_ENABLE_Z80)
    target_link_libraries(MegaDriveAudio PRIVATE mda_stem_export mda_rom_engine_selector)
    target_compile_definitions(MegaDriveAudio PRIVATE MDA_ROM_AUDIO_ENABLED=1)
endif()
if(MSVC)
    target_compile_options(MegaDriveAudio PRIVATE /W3 /utf-8)
else()
    target_compile_options(MegaDriveAudio PRIVATE -Wall -Wextra)
    target_link_options(MegaDriveAudio PRIVATE -municode)
endif()
set_target_properties(MegaDriveAudio PROPERTIES OUTPUT_NAME "MegaDriveAudio")


# v0.85.3: ensure a drained ROM timeline can resume after Stop.
if(BUILD_TESTING)
  add_executable(mda_test_rom_refill tests/test_rom_refill.cpp)
  target_include_directories(mda_test_rom_refill PRIVATE src)
  target_compile_features(mda_test_rom_refill PRIVATE cxx_std_17)
  add_test(NAME rom_refill_after_stop COMMAND mda_test_rom_refill)
endif()
