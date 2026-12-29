# CMakeLists.txt

cmake_minimum_required(VERSION 4.5)

project(sececdsa VERSION 0.1 LANGUAGES CXX)

find_package(Boost CONFIG REQUIRED COMPONENTS program_options multiprecision)
find_package(OpenSSL REQUIRED COMPONENTS Crypto)

add_executable(sececdsa
   src/main.cpp
   src/field.cpp
   src/point.cpp
   src/jacobian.cpp
   src/ecdsa.cpp
)

target_compile_features(sececdsa PRIVATE cxx_std_23)

target_link_libraries(sececdsa PRIVATE
   Boost::program_options
   OpenSSL::Crypto
)

target_compile_definitions(sececdsa PRIVATE
   SECECDSA_VERSION="${PROJECT_VERSION}"
)

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
   target_compile_options(sececdsa PRIVATE
      -Wall
      -Wextra
      -Wpedantic
      -Wconversion
      -Wsign-conversion
      -Wshadow
      -Wnon-virtual-dtor
      -Wold-style-cast
      $<$<CONFIG:Release>:-Werror>
   )
endif()

# Tests (CTest): run with `ctest --test-dir build-debug`
# One executable per module, so a failure names the subsystem.
# Each links only the sources it exercises; test_util.hpp is the
# shared dependency-free check harness.
enable_testing()

function(add_sececdsa_test name)
   add_executable(${name} ${ARGN})
   target_compile_features(${name} PRIVATE cxx_std_23)
   # Headers live in src/; linking Boost::program_options also supplies
   # the Boost include directories (multiprecision itself is header-only).
   target_include_directories(${name} PRIVATE src)
   target_link_libraries(${name} PRIVATE Boost::program_options)
   if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
      target_compile_options(${name} PRIVATE
         -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion
         -Wshadow -Wnon-virtual-dtor -Wold-style-cast)
   endif()
   add_test(NAME ${name} COMMAND ${name})
endfunction()

add_sececdsa_test(field_tests
   tests/test_field.cpp
   src/field.cpp)

add_sececdsa_test(point_tests
   tests/test_point.cpp
   src/field.cpp
   src/point.cpp)

add_sececdsa_test(jacobian_tests
   tests/test_jacobian.cpp
   src/field.cpp
   src/point.cpp
   src/jacobian.cpp)

add_sececdsa_test(ecdsa_tests
   tests/test_ecdsa.cpp
   src/field.cpp
   src/point.cpp
   src/ecdsa.cpp)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

