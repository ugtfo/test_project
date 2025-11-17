cmake_minimum_required(VERSION 3.12)
project(hatch_generator VERSION 1.0 LANGUAGES CXX)

# Установка стандарта C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Настройка компилятора для GNU
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic -O2")
endif()

# Основной исполняемый файл
add_executable(hatch_generator 
    src/HatchGenerator.cpp 
    src/main.cpp
)

# Установка путей для include файлов
target_include_directories(hatch_generator 
    PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Тестовый исполняемый файл
add_executable(test_hatch 
    test/test_hatch.cpp 
    src/HatchGenerator.cpp
)

target_include_directories(test_hatch 
    PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Отладочный исполняемый файл
add_executable(debug_hatch 
    test/test_debug.cpp 
    src/HatchGenerator.cpp
)

target_include_directories(debug_hatch 
    PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Настройка тестирования
enable_testing()
add_test(NAME BasicHatchTest COMMAND test_hatch)

# Пользовательские цели для удобства
add_custom_target(build_all
    DEPENDS hatch_generator test_hatch debug_hatch
    COMMENT "Building all targets"
)

add_custom_target(run_tests
    COMMAND ./test_hatch
    DEPENDS test_hatch
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Running tests"
)

# Информационное сообщение
message(STATUS "==========================================")
message(STATUS "Hatch Generator configured successfully!")
message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "==========================================")
message(STATUS "Available commands:")
message(STATUS "  make hatch_generator - Build main application")
message(STATUS "  make test_hatch      - Build test suite") 
message(STATUS "  make debug_hatch     - Build debug application")
message(STATUS "  make build_all       - Build all targets")
message(STATUS "  make run_tests       - Run tests")
message(STATUS "  ./hatch_generator --angle 45 --step 1 - Run main app")
message(STATUS "==========================================")