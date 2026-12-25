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

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

