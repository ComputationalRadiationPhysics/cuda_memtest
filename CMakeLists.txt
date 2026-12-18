################################################################################
# Required cmake version
################################################################################

cmake_minimum_required(VERSION 3.22)

################################################################################
# Project
################################################################################

include(CheckLanguage) # check for optional HIP language support

project(cuda_memtest VERSION 1.2.4 LANGUAGES CXX)

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}" CACHE PATH "install prefix" FORCE)
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif()

include(GNUInstallDirs)

################################################################################
# Options
################################################################################

set(CUDA_MEMTEST_BACKEND "cuda" CACHE STRING "Select the device backend used for cuda_memtest (cuda, hip or none).")
set_property(CACHE CUDA_MEMTEST_BACKEND PROPERTY STRINGS cuda hip none)

option(CUDA_MEMTEST_ENABLE_OPENCL "Build the OpenCL memory test when OpenCL is available." ON)
option(CUDA_MEMTEST_ENABLE_NVML "Use NVML when it is available." ON)
option(CUDA_MEMTEST_RELEASE "Disable runtime assertions." ON)
option(CUDA_MEMTEST_ADD_RPATH "Add RPATH entries to installed binaries." ON)

option(CUDA_MEMTEST_CUDA_SHOW_CODELINES "Emit CUDA source line information and keep intermediate files." OFF)
option(CUDA_MEMTEST_CUDA_SHOW_REGISTER "Print CUDA PTXAS register usage." OFF)

################################################################################
# Dependencies
################################################################################

if(NOT MSVC)
    set(THREADS_PREFER_PTHREAD_FLAG TRUE)
endif()

find_package(Threads REQUIRED)

if(CUDA_MEMTEST_BACKEND STREQUAL "cuda")
    enable_language(CUDA)
    find_package(CUDAToolkit REQUIRED)
elseif(CUDA_MEMTEST_BACKEND STREQUAL "hip")
    check_language(HIP)

    if(NOT CMAKE_HIP_COMPILER)
        message(FATAL_ERROR "HIP compiler not found. Set CUDA_MEMTEST_BACKEND=cuda or provide a HIP toolchain.")
    endif()

    enable_language(HIP)
    find_package(hip REQUIRED)

    set(CUDA_MEMTEST_HIP_MIN_VER 5.2)
    set(CUDA_MEMTEST_HIP_MAX_VER 6.1)

    # Compare only major and minor to avoid rejecting patch releases above the upper bound.
    set(_hip_MAJOR_MINOR_VERSION "${hip_VERSION_MAJOR}.${hip_VERSION_MINOR}")

    if(_hip_MAJOR_MINOR_VERSION VERSION_LESS CUDA_MEMTEST_HIP_MIN_VER
       OR _hip_MAJOR_MINOR_VERSION VERSION_GREATER CUDA_MEMTEST_HIP_MAX_VER)
        message(WARNING "HIP ${_hip_MAJOR_MINOR_VERSION} is not officially supported by cuda_memtest. Supported versions: ${CUDA_MEMTEST_HIP_MIN_VER} - ${CUDA_MEMTEST_HIP_MAX_VER}")
    endif()
elseif(CUDA_MEMTEST_BACKEND STREQUAL "none")
    message(STATUS "CUDA/HIP backend disabled; only ocl_memtest can be built")
else()
    message(FATAL_ERROR "Unsupported CUDA_MEMTEST_BACKEND '${CUDA_MEMTEST_BACKEND}'. Valid values are cuda, hip and none.")
endif()

if(CUDA_MEMTEST_ENABLE_OPENCL)
    find_package(OpenCL QUIET)
endif()

if(CUDA_MEMTEST_BACKEND STREQUAL "none" AND NOT (CUDA_MEMTEST_ENABLE_OPENCL AND OpenCL_FOUND))
    message(FATAL_ERROR "CUDA_MEMTEST_BACKEND=none requires OpenCL (enable CUDA_MEMTEST_ENABLE_OPENCL and install OpenCL).")
endif()

################################################################################
# Target configuration helper
################################################################################

function(cuda_memtest_configure_target target)
    set_target_properties(${target} PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF)

    if(NOT MSVC)
        target_compile_options(${target} PRIVATE
            $<$<COMPILE_LANGUAGE:CXX>:-Wall>
            $<$<COMPILE_LANGUAGE:HIP>:-Wall>)

        if(CMAKE_CUDA_COMPILER_ID STREQUAL "NVIDIA")
            target_compile_options(${target} PRIVATE
                $<$<COMPILE_LANGUAGE:CUDA>:-Xcompiler=-Wall>)
        elseif(CMAKE_CUDA_COMPILER_ID MATCHES "Clang")
            target_compile_options(${target} PRIVATE
                $<$<COMPILE_LANGUAGE:CUDA>:-Wall>)
        endif()
    else()
        target_compile_definitions(${target} PRIVATE
            _CRT_SECURE_NO_WARNINGS
            NOMINMAX
            WIN32_LEAN_AND_MEAN)
        target_compile_options(${target} PRIVATE
            $<$<COMPILE_LANGUAGE:CXX>:/W3>
            $<$<COMPILE_LANGUAGE:CXX>:/utf-8>)
        if(CMAKE_CUDA_COMPILER_ID STREQUAL "NVIDIA")
            target_compile_options(${target} PRIVATE
                $<$<COMPILE_LANGUAGE:CUDA>:-Xcompiler=/W3>
                $<$<COMPILE_LANGUAGE:CUDA>:-Xcompiler=/utf-8>)
        endif()
    endif()

    if(CUDA_MEMTEST_RELEASE)
        target_compile_definitions(${target} PRIVATE NDEBUG)
    endif()

    if(CUDA_MEMTEST_ADD_RPATH)
        if(APPLE)
            set(_cuda_memtest_rpath "@loader_path")
        elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
            set(_cuda_memtest_rpath "$ORIGIN")
        endif()

        if(_cuda_memtest_rpath AND NOT CMAKE_INSTALL_RPATH)
            set_target_properties(${target} PROPERTIES INSTALL_RPATH "${_cuda_memtest_rpath}")
        endif()

        if(NOT CMAKE_INSTALL_RPATH_USE_LINK_PATH)
            set_target_properties(${target} PROPERTIES INSTALL_RPATH_USE_LINK_PATH ON)
        endif()
    endif()
endfunction()

################################################################################
# cuda_memtest
################################################################################

if(NOT CUDA_MEMTEST_BACKEND STREQUAL "none")
    if(CUDA_MEMTEST_BACKEND STREQUAL "cuda")
        set_source_files_properties(tests.cpp cuda_memtest.cpp misc.cpp PROPERTIES LANGUAGE CUDA)
    elseif(CUDA_MEMTEST_BACKEND STREQUAL "hip")
        set_source_files_properties(tests.cpp cuda_memtest.cpp misc.cpp PROPERTIES LANGUAGE HIP)
    endif()

    add_executable(cuda_memtest
        tests.cpp
        misc.cpp
        cuda_memtest.cpp)

    cuda_memtest_configure_target(cuda_memtest)

    if(CUDA_MEMTEST_BACKEND STREQUAL "cuda")
        set_target_properties(cuda_memtest PROPERTIES
            CUDA_STANDARD 17
            CUDA_STANDARD_REQUIRED ON
            CUDA_EXTENSIONS OFF)

        target_link_libraries(cuda_memtest PRIVATE
            CUDA::cudart)

        if(CUDA_MEMTEST_ENABLE_NVML AND TARGET CUDA::nvml)
            message(STATUS "NVML found")
            target_link_libraries(cuda_memtest PRIVATE CUDA::nvml)
            target_compile_definitions(cuda_memtest PRIVATE ENABLE_NVML=1)
        elseif(CUDA_MEMTEST_ENABLE_NVML)
            message(STATUS "NVML not found, temperature monitoring disabled")
            target_compile_definitions(cuda_memtest PRIVATE ENABLE_NVML=0)
        else()
            message(STATUS "NVML disabled")
            target_compile_definitions(cuda_memtest PRIVATE ENABLE_NVML=0)
        endif()

        if(CUDA_MEMTEST_CUDA_SHOW_CODELINES)
            target_compile_options(cuda_memtest PRIVATE
                $<$<COMPILE_LANGUAGE:CUDA>:--source-in-ptx>
                $<$<COMPILE_LANGUAGE:CUDA>:-lineinfo>
                $<$<COMPILE_LANGUAGE:CUDA>:--keep>)
        endif()

        if(CUDA_MEMTEST_CUDA_SHOW_REGISTER)
            target_compile_options(cuda_memtest PRIVATE
                $<$<COMPILE_LANGUAGE:CUDA>:-Xcuda-ptxas=-v>)
        endif()
    else()
        set_target_properties(cuda_memtest PROPERTIES
            HIP_STANDARD 17
            HIP_STANDARD_REQUIRED ON
            HIP_EXTENSIONS OFF)

        target_link_libraries(cuda_memtest PRIVATE
            hip::host
            hip::device)

        target_compile_definitions(cuda_memtest PRIVATE
            "$<$<COMPILE_LANGUAGE:CXX>:__HIP_PLATFORM_AMD__>"
            ENABLE_NVML=0)
    endif()

    target_link_libraries(cuda_memtest PRIVATE Threads::Threads)
endif()

################################################################################
# ocl_memtest (optional)
################################################################################

if(CUDA_MEMTEST_ENABLE_OPENCL)
    if(OpenCL_FOUND)
        file(READ "${CMAKE_CURRENT_SOURCE_DIR}/ocl_memtest_kernels.cl" OPENCL_KERNEL_SOURCE)
        configure_file(opencl_source.h.in "${CMAKE_CURRENT_BINARY_DIR}/opencl_source.h" @ONLY)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/ocl_memtest_kernels.cl")
        add_executable(ocl_memtest
            ocl_tests.cpp
            ocl_memtest.cpp)
        target_include_directories(ocl_memtest PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
        cuda_memtest_configure_target(ocl_memtest)
        target_link_libraries(ocl_memtest PRIVATE
            Threads::Threads
            OpenCL::OpenCL)
    else()
        message(STATUS "OpenCL not found; ocl_memtest will not be built")
    endif()
endif()

################################################################################
# Install
################################################################################

set(_cuda_memtest_install_targets)
if(TARGET cuda_memtest)
    list(APPEND _cuda_memtest_install_targets cuda_memtest)
endif()
if(TARGET ocl_memtest)
    list(APPEND _cuda_memtest_install_targets ocl_memtest)
endif()

if(_cuda_memtest_install_targets)
    install(TARGETS ${_cuda_memtest_install_targets}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
