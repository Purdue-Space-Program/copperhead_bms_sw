### Usage:
### ```cmake
### add_driver(<driver_name> <driver source files>)
### ```
### `<driver_name>` should be the directory name. Source paths are relative to
### that directory. Drivers use the HAL, so only call this on non-Native
### targets; the call site holds the guard.
function(add_driver name)
    message("Adding driver: \"${name}\"")

    list(TRANSFORM ARGN PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/${name}/")
    add_library(${name} OBJECT ${ARGN})

    target_include_directories(${name} PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/${name}"
    )

    target_link_libraries(${name} PUBLIC etl stm_hal cmsis freertos_kernel platform)
endfunction()

### Usage:
### ```cmake
### add_core_library(<library_name> <directory> <source files>)
### ```
### Builds a HAL-free static library on every target, including Native.
### Source paths are relative to `<directory>`. Links `etl` only: no HAL,
### CMSIS or FreeRTOS includes are allowed in these sources.
function(add_core_library name dir)
    message("Adding core library: \"${name}\"")

    list(TRANSFORM ARGN PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/${dir}/")
    add_library(${name} STATIC ${ARGN})

    target_include_directories(${name} PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/${dir}"
    )

    target_link_libraries(${name} PUBLIC etl)
endfunction()

# Driver libraries are added here by the driver implementation:
#   add_core_library(...) on every target, then add_driver(...) inside
#   if(NOT "${TARGET}" STREQUAL "Native").

add_core_library(adbms1818_core adbms1818
    adbms1818_pec.cpp
    adbms1818_codec.cpp
    adbms1818_ntc.cpp
    adbms1818_freshness.cpp
    adbms1818_device.cpp
)

if(NOT "${TARGET}" STREQUAL "Native")
    add_driver(adbms1818
        adbms1818_stm32_port.cpp
        adbms1818.cpp
    )
    target_link_libraries(adbms1818 PUBLIC adbms1818_core)
endif()

add_core_library(ina280_core ina280
    ina280_scale.cpp
)

if(NOT "${TARGET}" STREQUAL "Native")
    add_driver(ina280
        ina280.cpp
    )
    target_link_libraries(ina280 PUBLIC ina280_core)
endif()
