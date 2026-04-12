cmake_minimum_required(VERSION 3.13)
project(XyceSolver LANGUAGES CXX)

# Enable C++14 standard
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_CXXWRAP_MODULE "Build CxxWrap module target for Julia" OFF)

# Build type default to Release
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Xyce and Trilinos configuration
set(XYCE_ROOT "" CACHE PATH "Path to Xyce installation")
set(TRILINOS_ROOT "" CACHE PATH "Path to Trilinos installation")
set(XYCE_USE_SHARED ON CACHE BOOL "Prefer shared libraries over static")
set(XYCE_LINK_STATIC OFF CACHE BOOL "Force static linkage when using manual library discovery")

if(XYCE_LINK_STATIC)
    set(XYCE_USE_SHARED OFF CACHE BOOL "Prefer shared libraries over static" FORCE)
endif()

set(XYCE_AVAILABLE FALSE)
set(XYCE_IS_SHARED FALSE)
set(XYCE_INCLUDE_DIR "")
set(XYCE_LIBRARY "")
set(XYCE_LIBRARY_IS_TARGET FALSE)
set(TRILINOS_INCLUDE_DIR "")
set(TRILINOS_TEUCHOS_LIBRARY "")
set(TRILINOS_EPETRA_LIBRARY "")
set(TRILINOS_NOX_LIBRARY "")
set(TRILINOS_LIBRARY_TARGET FALSE)

set(_package_search_paths)
if(XYCE_ROOT)
    list(APPEND _package_search_paths
        "${XYCE_ROOT}"
        "${XYCE_ROOT}/lib/cmake/Xyce"
        "${XYCE_ROOT}/lib64/cmake/Xyce")
endif()
if(TRILINOS_ROOT)
    list(APPEND _package_search_paths
        "${TRILINOS_ROOT}"
        "${TRILINOS_ROOT}/lib/cmake/Trilinos"
        "${TRILINOS_ROOT}/lib64/cmake/Trilinos")
endif()
if(_package_search_paths)
    list(PREPEND CMAKE_PREFIX_PATH ${_package_search_paths})
endif()

if(XYCE_ROOT)
    # Prefer installed Xyce package metadata. The build scripts install it.
    find_package(Xyce CONFIG QUIET)
    if(TARGET Xyce::XyceLib)
        set(XYCE_AVAILABLE TRUE)
        set(XYCE_LIBRARY Xyce::XyceLib)
        set(XYCE_LIBRARY_IS_TARGET TRUE)
        get_target_property(XYCE_LIBRARY_TYPE Xyce::XyceLib TYPE)
        if(XYCE_LIBRARY_TYPE STREQUAL "SHARED_LIBRARY")
            set(XYCE_IS_SHARED TRUE)
        endif()
        message(STATUS "Found Xyce package target: Xyce::XyceLib (${XYCE_LIBRARY_TYPE})")
    else()
        # Manual fallback for older installs that do not ship CMake package files.
        find_path(XYCE_INCLUDE_DIR
            NAMES N_CIR_Xyce.h
            PATHS
                ${XYCE_ROOT}/include
                /usr/include/xyce
                /usr/local/include/xyce
                /opt/Xyce/include
            PATH_SUFFIXES Xyce xyce
        )

        if(XYCE_LINK_STATIC)
            set(_old_xyce_suffixes ${CMAKE_FIND_LIBRARY_SUFFIXES})
            set(CMAKE_FIND_LIBRARY_SUFFIXES ${CMAKE_STATIC_LIBRARY_SUFFIX})
        endif()

        if(XYCE_USE_SHARED)
            find_library(XYCE_LIBRARY
                NAMES xyce Xyce libxyce
                PATHS
                    ${XYCE_ROOT}/lib
                    /usr/lib
                    /usr/local/lib
                    /opt/Xyce/lib
            )
        endif()

        if(NOT XYCE_LIBRARY)
            find_library(XYCE_LIBRARY
                NAMES xyce Xyce libxyce
                PATHS
                    ${XYCE_ROOT}/lib
                    /usr/lib
                    /usr/local/lib
                    /opt/Xyce/lib
            )
        endif()

        if(XYCE_LINK_STATIC)
            set(CMAKE_FIND_LIBRARY_SUFFIXES ${_old_xyce_suffixes})
        endif()

        if(XYCE_LIBRARY)
            set(XYCE_AVAILABLE TRUE)
            if(XYCE_LIBRARY MATCHES "\\.so(\\.|$)")
                set(XYCE_IS_SHARED TRUE)
            endif()
        endif()
    endif()
endif()

# Trilinos is carried transitively by the Xyce package. Keep a fallback for
# manual Xyce installs so static users still have a workable configuration.
find_package(Trilinos CONFIG QUIET)
if(TARGET Trilinos::all_selected_libs)
    set(TRILINOS_LIBRARY_TARGET TRUE)
    message(STATUS "Found Trilinos package target: Trilinos::all_selected_libs")
else()
    find_path(TRILINOS_INCLUDE_DIR
        NAMES Teuchos_ConfigDefs.hpp
        PATHS
            ${TRILINOS_ROOT}/include
            ${XYCE_ROOT}/include
            /usr/include
            /usr/local/include
            /opt/trilinos/include
        PATH_SUFFIXES trilinos Trilinos
    )

    find_library(TRILINOS_TEUCHOS_LIBRARY
        NAMES teuchos_core teuchos Teuchos
        PATHS
            ${TRILINOS_ROOT}/lib
            ${XYCE_ROOT}/lib
            /usr/lib
            /usr/local/lib
            /opt/trilinos/lib
            /opt/Xyce/lib
    )

    find_library(TRILINOS_EPETRA_LIBRARY
        NAMES epetra Epetra
        PATHS
            ${TRILINOS_ROOT}/lib
            ${XYCE_ROOT}/lib
            /usr/lib
            /usr/local/lib
            /opt/trilinos/lib
            /opt/Xyce/lib
    )

    find_library(TRILINOS_NOX_LIBRARY
        NAMES nox NOX
        PATHS
            ${TRILINOS_ROOT}/lib
            ${XYCE_ROOT}/lib
            /usr/lib
            /usr/local/lib
            /opt/trilinos/lib
            /opt/Xyce/lib
    )
endif()

# Include directories for manual discovery only.
include_directories(
    ${CMAKE_SOURCE_DIR}/include
)

if(XYCE_INCLUDE_DIR AND NOT XYCE_LIBRARY_IS_TARGET)
    include_directories(${XYCE_INCLUDE_DIR})
endif()

if(TRILINOS_INCLUDE_DIR AND NOT TRILINOS_LIBRARY_TARGET)
    include_directories(${TRILINOS_INCLUDE_DIR})
endif()

if(XYCE_AVAILABLE)
    add_compile_definitions(XYCE_AVAILABLE)
    if(XYCE_IS_SHARED)
        add_compile_definitions(XYCE_USE_SHARED)
        message(STATUS "Linking against Xyce SHARED library")
    else()
        message(STATUS "Linking against Xyce STATIC library")
    endif()
else()
    message(WARNING
        "Xyce library not found. The project will compile without Xyce support. "
        "Set -DXYCE_ROOT=<install-prefix> after building Xyce with scripts/build_xyce.sh."
    )
endif()

# Core library sources (reusable for CxxWrap and other integrations)
set(CORE_SOURCES
    ${CMAKE_SOURCE_DIR}/src/CircuitTemplate.cpp
    ${CMAKE_SOURCE_DIR}/src/Component.cpp
    ${CMAKE_SOURCE_DIR}/src/SimulationData.cpp
    ${CMAKE_SOURCE_DIR}/src/SimulationConfig.cpp
    ${CMAKE_SOURCE_DIR}/src/SimulationManager.cpp
    ${CMAKE_SOURCE_DIR}/src/TextPathUtils.cpp
    ${CMAKE_SOURCE_DIR}/src/XyceSimulator.cpp
    ${CMAKE_SOURCE_DIR}/src/JlXyceWrapper.cpp
)

add_library(xycesolver_core SHARED ${CORE_SOURCES})
target_include_directories(xycesolver_core PUBLIC ${CMAKE_SOURCE_DIR}/include)

if(XYCE_AVAILABLE)
    target_link_libraries(xycesolver_core PRIVATE ${XYCE_LIBRARY})

    # Shared installs need a runtime search path when consumed from the local prefix.
    if(XYCE_IS_SHARED AND XYCE_ROOT)
        set_target_properties(xycesolver_core PROPERTIES
            INSTALL_RPATH "${XYCE_ROOT}/lib"
            BUILD_RPATH "${XYCE_ROOT}/lib"
        )
    endif()
endif()

if(TRILINOS_LIBRARY_TARGET)
    if(NOT XYCE_LIBRARY_IS_TARGET)
        target_link_libraries(xycesolver_core PRIVATE Trilinos::all_selected_libs)
    endif()
else()
    set(PROJECT_LIBRARIES)

    if(TRILINOS_TEUCHOS_LIBRARY)
        list(APPEND PROJECT_LIBRARIES ${TRILINOS_TEUCHOS_LIBRARY})
    endif()

    if(TRILINOS_EPETRA_LIBRARY)
        list(APPEND PROJECT_LIBRARIES ${TRILINOS_EPETRA_LIBRARY})
    endif()

    if(TRILINOS_NOX_LIBRARY)
        list(APPEND PROJECT_LIBRARIES ${TRILINOS_NOX_LIBRARY})
    endif()

    if(PROJECT_LIBRARIES)
        target_link_libraries(xycesolver_core PRIVATE ${PROJECT_LIBRARIES})
    endif()
endif()

target_compile_options(xycesolver_core PRIVATE -Wall -Wextra -Wpedantic)

# Create executable frontend
add_executable(${PROJECT_NAME} ${CMAKE_SOURCE_DIR}/src/main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE xycesolver_core)
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)

if(XYCE_AVAILABLE AND XYCE_IS_SHARED AND XYCE_ROOT)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        INSTALL_RPATH "${XYCE_ROOT}/lib"
        BUILD_RPATH "${XYCE_ROOT}/lib"
    )
endif()

if(BUILD_CXXWRAP_MODULE)
    find_package(JlCxx CONFIG QUIET)
    if(TARGET JlCxx::cxxwrap_julia)
        add_library(xycesolver_julia MODULE ${CMAKE_SOURCE_DIR}/bindings/cpp/jl_xyce_module.cpp)
        target_include_directories(xycesolver_julia PRIVATE ${CMAKE_SOURCE_DIR}/include)
        target_link_libraries(xycesolver_julia PRIVATE xycesolver_core JlCxx::cxxwrap_julia)
        if(TARGET JlCxx::cxxwrap_julia_stl)
            target_link_libraries(xycesolver_julia PRIVATE JlCxx::cxxwrap_julia_stl)
        endif()

        set(_xyce_module_rpath "$ORIGIN")
        if(XYCE_AVAILABLE AND XYCE_IS_SHARED AND XYCE_ROOT)
            list(APPEND _xyce_module_rpath "${XYCE_ROOT}/lib")
        endif()

        set_target_properties(xycesolver_julia PROPERTIES
            PREFIX ""
            OUTPUT_NAME "xycesolver_julia"
            INSTALL_RPATH "${_xyce_module_rpath}"
            BUILD_RPATH "${_xyce_module_rpath}"
        )

        install(TARGETS xycesolver_julia DESTINATION lib)

        message(STATUS "✓ CxxWrap module: ENABLED (xycesolver_julia)")
    else()
        message(WARNING "BUILD_CXXWRAP_MODULE=ON but JlCxx::cxxwrap_julia not found. Module target will be skipped.")
    endif()
endif()

# Install targets
install(TARGETS ${PROJECT_NAME} DESTINATION bin)
install(TARGETS xycesolver_core DESTINATION lib)
install(DIRECTORY ${CMAKE_SOURCE_DIR}/include/ DESTINATION include FILES_MATCHING PATTERN "*.h")

# Print configuration summary
message(STATUS "=======================================")
message(STATUS "Project: ${PROJECT_NAME}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Xyce Include: ${XYCE_INCLUDE_DIR}")
message(STATUS "Xyce Library: ${XYCE_LIBRARY}")
message(STATUS "Xyce Shared: ${XYCE_IS_SHARED}")
message(STATUS "Trilinos Include: ${TRILINOS_INCLUDE_DIR}")
message(STATUS "Trilinos Teuchos: ${TRILINOS_TEUCHOS_LIBRARY}")
message(STATUS "Build CxxWrap Module: ${BUILD_CXXWRAP_MODULE}")
message(STATUS "=======================================")

if(XYCE_AVAILABLE)
    message(STATUS "✓ Xyce support: ENABLED")
    if(XYCE_IS_SHARED)
        message(STATUS "  Runtime: export LD_LIBRARY_PATH=${XYCE_ROOT}/lib:\$LD_LIBRARY_PATH")
    endif()
else()
    message(STATUS "✗ Xyce support: DISABLED (library not found)")
    message(STATUS "  Build Xyce: ./scripts/build_xyce.sh <source> <install-prefix> [shared|static]")
    message(STATUS "  Then configure: cmake -DXYCE_ROOT=<path> -DXYCE_LINK_STATIC=ON ..")
endif()
message(STATUS "=======================================")
