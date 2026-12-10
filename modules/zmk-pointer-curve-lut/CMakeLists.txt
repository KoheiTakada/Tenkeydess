if(CONFIG_ZMK_INPUT_PROCESSOR_CURVE_LUT)
  zephyr_include_directories(include)
  zephyr_library()
  zephyr_library_sources(
    src/curve_lut_core.c
    src/input_processor_curve_lut.c
  )
endif()
