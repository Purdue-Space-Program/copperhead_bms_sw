# Usage:
#
# ```cmake
# add_app(<app_name> <source files>)
# ```
#
# `<app_name>` should be the directory name. Source paths are relative to that
# directory.

function(add_app name)
  message("Adding application: \"${name}\"")

  list(TRANSFORM ARGN PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/${name}/")
  add_executable(${name} ${ARGN})

  target_include_directories(${name} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/${name}"
    )

  target_link_libraries(${name} PRIVATE etl freertos_kernel)

  if(NOT "${TARGET}" STREQUAL "Native")
    target_link_libraries(${name} PRIVATE stm_hal)
  endif()

endfunction()

# The application uses the HAL, so it is not built on Native.
if(NOT "${TARGET}" STREQUAL "Native")
  add_app(src

  main.cpp
  constants.hpp

  task-fsm.cpp
  task-fsm.hpp

  task-command.cpp
  task-command.hpp

  task-telem.cpp
  task-telem.hpp

  driver-uart.cpp

  driver-bus.cpp

  bench.cpp
  bench.hpp
  )

  target_link_libraries(src PRIVATE platform adbms1818 ina280)

  if(DEFINED PLATFORM_BENCH AND NOT "${PLATFORM_BENCH}" STREQUAL "")
    target_compile_definitions(src PRIVATE PLATFORM_BENCH=${PLATFORM_BENCH})
  endif()
endif()
