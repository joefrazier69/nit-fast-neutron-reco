cmake_minimum_required(VERSION 3.16)
project(EMULSION VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Geant4 REQUIRED ui_all vis_all)
find_package(ROOT REQUIRED COMPONENTS Core RIO Tree Hist)

include(${Geant4_USE_FILE})
include(${ROOT_USE_FILE})

include_directories(${PROJECT_SOURCE_DIR}/include)

file(GLOB SOURCES ${PROJECT_SOURCE_DIR}/src/*.cc)

add_executable(emulsion sim2.cc ${SOURCES})

target_link_libraries(emulsion
    ${Geant4_LIBRARIES}
    ${ROOT_LIBRARIES})

# Copy macros to build directory
file(GLOB MACROS ${PROJECT_SOURCE_DIR}/macros/*.mac)
foreach(MAC ${MACROS})
    configure_file(${MAC}
        ${PROJECT_BINARY_DIR}/${MAC_NAME} COPYONLY)
    get_filename_component(MAC_NAME ${MAC} NAME)
    configure_file(${MAC}
        ${PROJECT_BINARY_DIR}/${MAC_NAME} COPYONLY)
endforeach()

message(STATUS "Geant4 version : ${Geant4_VERSION}")
message(STATUS "ROOT version   : ${ROOT_VERSION}")