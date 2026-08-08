# SPDX-License-Identifier: Apache-2.0
# Build the QuantLib-based Asian reference program `asian_ql`.
#
# QuantLib is pinned to a FIXED version (v1.38) and fetched + built from source
# via FetchContent, so the reference prices are reproducible across macOS,
# linux/amd64 and linux/arm64. Boost is required (headers; QuantLib finds it).
#
# First configure builds QuantLib from source and is slow (~10-20 min); it is
# cached thereafter. To use a preinstalled QuantLib instead, configure with
#   -DUSE_SYSTEM_QUANTLIB=ON   (expects find_package(QuantLib) to succeed).
cmake_minimum_required(VERSION 3.20)
project(asian_quantlib CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(QUANTLIB_VERSION "v1.38" CACHE STRING "Pinned QuantLib git tag")
option(USE_SYSTEM_QUANTLIB "Use an installed QuantLib via find_package" OFF)

find_package(Boost REQUIRED)

if(USE_SYSTEM_QUANTLIB)
  find_package(QuantLib REQUIRED)
  set(QL_TARGET QuantLib::QuantLib)
else()
  include(FetchContent)
  # QuantLib's own CMake honours these; keep the build lean and reproducible.
  set(QL_BUILD_EXAMPLES   OFF CACHE BOOL "" FORCE)
  set(QL_BUILD_TEST_SUITE OFF CACHE BOOL "" FORCE)
  set(QL_BUILD_BENCHMARK  OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(
    QuantLib
    GIT_REPOSITORY https://github.com/lballabio/QuantLib.git
    GIT_TAG        ${QUANTLIB_VERSION}
    GIT_SHALLOW    TRUE
  )
  FetchContent_MakeAvailable(QuantLib)
  # Under FetchContent the in-tree library target is `ql_library`; the namespaced
  # `QuantLib::QuantLib` alias only exists via the installed config package.
  set(QL_TARGET ql_library)
endif()

add_executable(asian_ql asian_ql.cpp)
target_link_libraries(asian_ql PRIVATE ${QL_TARGET})

# curve_ql — European prices + discount factors under a NON-FLAT term structure.
# The external absolute reference for yield-curve pricing (the formulettes
# analytics are flat-rate only and cannot anchor a curve).
add_executable(curve_ql curve_ql.cpp)
target_link_libraries(curve_ql PRIVATE ${QL_TARGET})

# basket_ql — two-asset min/max Europeans three ways: Stulz analytic, MC (with
# an error estimate) and 2-D PDE. The independent references for the
# formulettes basket analytics, which have no other cross-check in this repo:
# the engine's MC is single-asset and its PDE endpoints are all 1-D in spot.
add_executable(basket_ql basket_ql.cpp)
target_link_libraries(basket_ql PRIVATE ${QL_TARGET})
