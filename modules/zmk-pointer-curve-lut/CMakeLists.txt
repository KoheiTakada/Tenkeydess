if(CONFIG_ZMK_INPUT_PROCESSOR_CURVE_LUT)
  zephyr_include_directories(include)
  zephyr_library()
  # ZMK 本体の drivers/input_processor.h などを参照するため（モジュール外からのビルドでは自動で入らない）
  zephyr_library_include_directories(${APPLICATION_SOURCE_DIR}/include)
  zephyr_library_sources(
    src/curve_lut_core.c
    src/input_processor_curve_lut.c
  )
endif()
