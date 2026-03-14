cmake_minimum_required(VERSION 3.15)
project(SupremeBypassEngine VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DWINDIVERT_EXPORTS")

# Определяем платформу
if(WIN32)
    set(PLATFORM_WINDOWS TRUE)
    add_definitions(-D_WIN32_WINNT=0x0601)  # Windows 7+
endif()

# Ищем WinDivert
find_path(WINDIVERT_INCLUDE_DIR
    NAMES windivert.h
    PATHS ${CMAKE_SOURCE_DIR}/third_party/windivert/include
          ${CMAKE_SOURCE_DIR}/../third_party/windivert/include
          ${CMAKE_SOURCE_DIR}/deps/windivert/include
)

find_library(WINDIVERT_LIBRARY
    NAMES WinDivert WinDivert64
    PATHS ${CMAKE_SOURCE_DIR}/third_party/windivert/lib/x64
          ${CMAKE_SOURCE_DIR}/../third_party/windivert/lib/x64
          ${CMAKE_SOURCE_DIR}/deps/windivert/lib/x64
)

if(NOT WINDIVERT_INCLUDE_DIR OR NOT WINDIVERT_LIBRARY)
    message(FATAL_ERROR "WinDivert not found. Please download from https://github.com/basil00/Divert")
endif()

message(STATUS "WinDivert include: ${WINDIVERT_INCLUDE_DIR}")
message(STATUS "WinDivert library: ${WINDIVERT_LIBRARY}")

# Ищем OpenSSL для ALT5 стратегии
find_package(OpenSSL REQUIRED)

# Все исходники
file(GLOB_RECURSE ENGINE_SOURCES
    "src/*.cpp"
    "src/protocols/*.cpp"
    "src/modifiers/*.cpp"
    "src/strategies/*.cpp"
)

# Заголовочные файлы
file(GLOB_RECURSE ENGINE_HEADERS
    "include/*.hpp"
)

# Создаем исполняемый файл
add_executable(${PROJECT_NAME} ${ENGINE_SOURCES} ${ENGINE_HEADERS})

# Инклюды
target_include_directories(${PROJECT_NAME} PRIVATE
    include
    ${WINDIVERT_INCLUDE_DIR}
    ${OPENSSL_INCLUDE_DIR}
)

# Линковка
target_link_libraries(${PROJECT_NAME} PRIVATE
    ${WINDIVERT_LIBRARY}
    ${OPENSSL_LIBRARIES}
    ws2_32
    iphlpapi
)

# Для Windows добавляем дополнительные флаги
if(WIN32)
    target_compile_options(${PROJECT_NAME} PRIVATE /MT /O2 /GL)
    target_link_options(${PROJECT_NAME} PRIVATE /LTCG)
    
    # Ресурсы (иконка, версия)
    target_sources(${PROJECT_NAME} PRIVATE resource.rc)
endif()

# Установка
install(TARGETS ${PROJECT_NAME} DESTINATION bin)

# Тесты
enable_testing()
add_subdirectory(tests)

# Пакет
set(CPACK_GENERATOR "ZIP")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
include(CPack)