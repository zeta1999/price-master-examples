# SPDX-License-Identifier: Apache-2.0
# Standalone build of the Apache-licensed `formulettes` analytics (a verbatim
# copy from the Sibelius repo) plus a small `asian_cli` used by the example
# comparison harness. This build has NO dependency on the Sibelius engine.
cmake_minimum_required(VERSION 3.16)
project(formulettes_examples CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# The analytics are header-only; the *_cli tools only need the headers here.
add_executable(asian_cli asian_cli.cpp)
target_include_directories(asian_cli PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# barrier_cli: continuous Reiner–Rubinstein + Broadie–Glasserman–Kou discrete.
add_executable(barrier_cli barrier_cli.cpp)
target_include_directories(barrier_cli PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# basket_cli: two-asset min/max (worst-of / best-of) European options, Stulz.
add_executable(basket_cli basket_cli.cpp)
target_include_directories(basket_cli PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Optional: build the upstream test harness too, so `ci.sh` can run the same
# analytics unit tests that ship in the Sibelius repo (incl. the Asian tests).
option(FORMULETTES_TESTS "Build the formulettes test harness" ON)
if(FORMULETTES_TESTS)
  add_executable(TestSibeliusFormulettes
    TestSibelius.cpp TestBlackScholes.cpp TestSpline.cpp TestNormal.cpp
    TestQuantoAnalytics.cpp TestBasketAnalytics.cpp TestBarrierAnalytics.cpp
    TestAsianAnalytics.cpp
    Enum.cpp Sibelius.cpp BlackScholes.cpp Spline.cpp Normal.cpp
    QuantoAnalytics.cpp BasketAnalytics.cpp BarrierAnalytics.cpp AsianAnalytics.cpp)
  target_include_directories(TestSibeliusFormulettes PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
  if(NOT WIN32)
    target_link_libraries(TestSibeliusFormulettes ${CMAKE_DL_LIBS} pthread)
  endif()
endif()
