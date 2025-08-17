cmake_minimum_required(VERSION 3.10)
project(PotholeDetection)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find OpenCV package
find_package(OpenCV REQUIRED)

# Include directories
include_directories(${OpenCV_INCLUDE_DIRS})

# Add executable
add_executable(pothole_detector pothole_detector.cpp)

# Link libraries
target_link_libraries(pothole_detector ${OpenCV_LIBS})

# Set compiler flags
if(MSVC)
    target_compile_options(pothole_detector PRIVATE /W4)
else()
    target_compile_options(pothole_detector PRIVATE -Wall -Wextra -O2)
endif()

# Create shared library for web integration
add_library(pothole_detector_lib SHARED pothole_detector.cpp)
target_link_libraries(pothole_detector_lib ${OpenCV_LIBS})

# Set output directory
set_target_properties(pothole_detector PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

set_target_properties(pothole_detector_lib PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib
)

# Print OpenCV information
message(STATUS "OpenCV version: ${OpenCV_VERSION}")
message(STATUS "OpenCV libraries: ${OpenCV_LIBS}")
message(STATUS "OpenCV include path: ${OpenCV_INCLUDE_DIRS}")

# Install targets
install(TARGETS pothole_detector pothole_detector_lib
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

# Copy OpenCV DLLs on Windows (if needed)
if(WIN32)
    file(GLOB OpenCV_DLLS "${OpenCV_DIR}/bin/*.dll")
    install(FILES ${OpenCV_DLLS} DESTINATION bin)
endif()
