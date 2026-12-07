cmake_minimum_required(VERSION 3.19)

project(SensorControlCHOP
    VERSION 1.0.0
    DESCRIPTION "TouchDesigner custom CHOP for sensor data acquisition"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find TouchDesigner
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
find_package(TouchDesigner REQUIRED)

# Source files
set(SOURCES
    src/SensorControlCHOP.cpp
    src/Parameters.cpp
    src/SerialPort.cpp
    src/SensorProtocol.cpp
)

set(HEADERS
    include/SensorControlCHOP.h
    include/CHOP_CPlusPlusBase.h
    include/CPlusPlus_Common.h
    src/Parameters.h
    src/SerialPort.h
    src/SensorProtocol.h
    src/CircularBuffer.h
)

# Create the plugin library
add_library(${PROJECT_NAME} MODULE
    ${SOURCES}
    ${HEADERS}
)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${TOUCHDESIGNER_INCLUDE_DIR}
)

# Platform-specific configuration
if(WIN32)
    # Windows: Link with setupapi for serial port enumeration
    target_link_libraries(${PROJECT_NAME} PRIVATE
        setupapi
    )
    
    # Set output name and properties
    set_target_properties(${PROJECT_NAME} PROPERTIES
        OUTPUT_NAME "SensorControlCHOP"
        SUFFIX ".dll"
        PREFIX ""
    )
    
    # MSVC specific flags
    if(MSVC)
        target_compile_options(${PROJECT_NAME} PRIVATE
            /W4
            /WX-
            /permissive-
            /Zc:__cplusplus
        )
        
        # Runtime library
        set_property(TARGET ${PROJECT_NAME} PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
        )
    endif()
    
elseif(APPLE)
    # macOS: Framework for serial I/O
    find_library(IOKIT_FRAMEWORK IOKit)
    find_library(COREFOUNDATION_FRAMEWORK CoreFoundation)
    
    target_link_libraries(${PROJECT_NAME} PRIVATE
        ${IOKIT_FRAMEWORK}
        ${COREFOUNDATION_FRAMEWORK}
    )
    
    set_target_properties(${PROJECT_NAME} PROPERTIES
        OUTPUT_NAME "SensorControlCHOP"
        BUNDLE TRUE
        BUNDLE_EXTENSION "plugin"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist.in"
    )
    
elseif(UNIX)
    # Linux: No additional libraries needed for serial
    set_target_properties(${PROJECT_NAME} PROPERTIES
        OUTPUT_NAME "SensorControlCHOP"
        SUFFIX ".so"
        PREFIX ""
    )
    
    target_compile_options(${PROJECT_NAME} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

# Optimization flags for Release
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    if(MSVC)
        target_compile_options(${PROJECT_NAME} PRIVATE /O2)
    else()
        target_compile_options(${PROJECT_NAME} PRIVATE -O3)
    endif()
endif()

# Installation
if(DEFINED TD_INSTALLATION_PATH)
    if(WIN32)
        install(TARGETS ${PROJECT_NAME}
            RUNTIME DESTINATION "${TD_INSTALLATION_PATH}/Plugins"
        )
    elseif(APPLE)
        install(TARGETS ${PROJECT_NAME}
            BUNDLE DESTINATION "${TD_INSTALLATION_PATH}/Contents/MacOS/Plugins"
        )
    else()
        install(TARGETS ${PROJECT_NAME}
            LIBRARY DESTINATION "${TD_INSTALLATION_PATH}/Plugins"
        )
    endif()
else()
    message(STATUS "TD_INSTALLATION_PATH not set. Plugin will be built but not installed.")
    message(STATUS "Set with: -DTD_INSTALLATION_PATH=/path/to/TouchDesigner")
endif()

# Print configuration summary
message(STATUS "")
message(STATUS "Configuration Summary:")
message(STATUS "  Project:          ${PROJECT_NAME} ${PROJECT_VERSION}")
message(STATUS "  Build Type:       ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ Standard:     ${CMAKE_CXX_STANDARD}")
message(STATUS "  Compiler:         ${CMAKE_CXX_COMPILER_ID}")
if(DEFINED TD_INSTALLATION_PATH)
    message(STATUS "  TD Install Path:  ${TD_INSTALLATION_PATH}")
else()
    message(STATUS "  TD Install Path:  NOT SET")
endif()
message(STATUS "")
