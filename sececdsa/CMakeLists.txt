# CMakeLists.txt

cmake_minimum_required(VERSION 4.5)

project(sececdsa VERSION 0.1 LANGUAGES CXX)

find_package(Boost CONFIG REQUIRED COMPONENTS program_options multiprecision)
find_package(OpenSSL REQUIRED COMPONENTS Crypto)

add_executable(sececdsa
   src/main.cpp
   src/field.cpp
   src/point.cpp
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
# Dependency-free test executable; add new add_test() entries as
# features land (e.g. field / point / ecdsa split tests).
enable_testing()
add_executable(sececdsa_tests
   tests/test_sececdsa.cpp
   src/field.cpp
   src/point.cpp
   src/ecdsa.cpp
)

target_compile_features(sececdsa_tests PRIVATE cxx_std_23)

# Headers live in src/; linking Boost::program_options also supplies the
# Boost include directories (multiprecision itself is header-only).
target_include_directories(sececdsa_tests PRIVATE src)
target_link_libraries(sececdsa_tests PRIVATE Boost::program_options)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
   target_compile_options(sececdsa_tests PRIVATE
      -Wall
      -Wextra
      -Wpedantic
      -Wconversion
      -Wsign-conversion
      -Wshadow
      -Wnon-virtual-dtor
      -Wold-style-cast
   )
endif()

add_test(NAME sececdsa_tests COMMAND sececdsa_tests)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

