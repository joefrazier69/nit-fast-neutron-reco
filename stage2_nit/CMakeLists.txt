cmake_minimum_required(VERSION 3.16 FATAL_ERROR)
project(emulsion)

# ── Geant4 ───────────────────────────────────────────────────────
find_package(Geant4 REQUIRED ui_all vis_all)
include(${Geant4_USE_FILE})

# ── Source / headers ─────────────────────────────────────────────
include_directories(${PROJECT_SOURCE_DIR}/include)

file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)

# ── Executable ───────────────────────────────────────────────────
add_executable(emulsion sim2.cc ${sources} ${headers})
target_link_libraries(emulsion ${Geant4_LIBRARIES})

# ── Copy macros and the Stage-1 source spectrum into build dir ───
set(RUN_FILES test1.mac vis.mac stage2_source.dat)
foreach(_f ${RUN_FILES})
    if(EXISTS ${PROJECT_SOURCE_DIR}/${_f})
        configure_file(
            ${PROJECT_SOURCE_DIR}/${_f}
            ${PROJECT_BINARY_DIR}/${_f}
            COPYONLY)
    endif()
endforeach()
