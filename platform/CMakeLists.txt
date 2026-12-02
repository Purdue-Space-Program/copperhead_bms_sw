if(NOT "${TARGET}" STREQUAL "Native")
  add_library(platform OBJECT
      board.cpp
      hal_timebase_tim17.c
      interrupts.c
      fault.cpp
      watchdog.cpp
  )

  target_include_directories(platform PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

  target_link_libraries(platform PUBLIC stm_hal cmsis freertos_kernel etl)
endif()
