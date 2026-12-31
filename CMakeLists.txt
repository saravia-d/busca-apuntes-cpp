cmake_minimum_required(VERSION 3.20)
project(busca_apuntes VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8 /permissive-)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(apuntes STATIC src/buscador.cpp)
target_include_directories(apuntes PUBLIC include)

add_executable(busca-apuntes src/main.cpp src/herramientas.cpp)
target_link_libraries(busca-apuntes PRIVATE apuntes)

if(MINGW)
    target_link_options(busca-apuntes PRIVATE -municode)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(pruebas-apuntes tests/pruebas.cpp)
    target_link_libraries(pruebas-apuntes PRIVATE apuntes)
    add_test(NAME buscador COMMAND pruebas-apuntes)
endif()
