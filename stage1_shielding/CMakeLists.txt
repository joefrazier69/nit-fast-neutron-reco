cmake_minimum_required(VERSION 3.16 FATAL_ERROR)
project(stage1_shielding)

# ── Geant4 ───────────────────────────────────────────────────────
find_package(Geant4 REQUIRED ui_all vis_all)
include(${Geant4_USE_FILE})

# ── Source / headers ─────────────────────────────────────────────
include_directories(${PROJECT_SOURCE_DIR}/include)

file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)

# ── Executable ───────────────────────────────────────────────────
add_executable(stage1_shielding main.cc ${sources} ${headers})
target_link_libraries(stage1_shielding ${Geant4_LIBRARIES})

# ── Copy macros into build dir ───────────────────────────────────
set(MAC_FILES run.mac vis.mac)
foreach(_mac ${MAC_FILES})
    if(EXISTS ${PROJECT_SOURCE_DIR}/${_mac})
        configure_file(
            ${PROJECT_SOURCE_DIR}/${_mac}
            ${PROJECT_BINARY_DIR}/${_mac}
            COPYONLY)
    endif()
endforeach()
