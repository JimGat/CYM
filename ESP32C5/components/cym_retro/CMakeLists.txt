# Keep ordinary/unsupported profiles free of emulator static state.
set(retro_sources)
if(CONFIG_BOARD_WS_C5_28 OR CONFIG_BOARD_WS_C5_35)
 set(retro_sources "retro_library.c" "retro_session.c" "retro_core.c" "vendor/minigb_apu.c")
endif()
idf_component_register(SRCS ${retro_sources} INCLUDE_DIRS "include" PRIV_INCLUDE_DIRS "vendor")
if(CONFIG_BOARD_WS_C5_28 OR CONFIG_BOARD_WS_C5_35)
 target_compile_definitions(${COMPONENT_LIB} PRIVATE MINIGB_APU_AUDIO_FORMAT_S16SYS AUDIO_SAMPLE_RATE=22050)
endif()
