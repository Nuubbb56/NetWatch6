cmake_minimum_required(VERSION 3.20)

project(NetWatch6 VERSION 0.1.0 LANGUAGES CXX)

option(NETWATCH6_BUILD_TESTS "Build the automated test suite" ON)
option(NETWATCH6_WITH_SQLITE "Enable SQLite storage when SQLite3 is available" ON)
option(NETWATCH6_WITH_PI "Enable Raspberry Pi monitoring via Prometheus Node Exporter" OFF)
option(NETWATCH6_WITH_MARIADB "Build the optional local MariaDB CSV importer" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(netwatch6_core STATIC
    src/application.cpp
    src/config_loader.cpp
    src/csv.cpp
    src/dashboard.cpp
    src/ipv6.cpp
    src/logger.cpp
    src/measurement.cpp
    src/measurement_store.cpp
    src/network_probe.cpp
    src/output_file.cpp
    src/status_json.cpp
)

target_include_directories(netwatch6_core PUBLIC include)
target_compile_definitions(netwatch6_core PUBLIC NETWATCH6_VERSION="${PROJECT_VERSION}")
target_link_libraries(netwatch6_core PUBLIC Threads::Threads)

if(MSVC)
    target_compile_options(netwatch6_core PRIVATE /W4 /permissive- /EHsc /utf-8)
else()
    target_compile_options(netwatch6_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

if(WIN32)
    target_link_libraries(netwatch6_core PRIVATE ws2_32)
endif()

if(NETWATCH6_WITH_SQLITE)
    find_package(SQLite3 QUIET)
endif()

if(NETWATCH6_WITH_SQLITE AND SQLite3_FOUND)
    target_sources(netwatch6_core PRIVATE src/sqlite_measurement_store.cpp)
    target_link_libraries(netwatch6_core PRIVATE SQLite::SQLite3)
    target_compile_definitions(netwatch6_core PUBLIC NETWATCH6_HAS_SQLITE=1)
    message(STATUS "NetWatch6: SQLite storage enabled")
else()
    target_compile_definitions(netwatch6_core PUBLIC NETWATCH6_HAS_SQLITE=0)
    if(NETWATCH6_WITH_SQLITE)
        message(STATUS "NetWatch6: SQLite not found; CSV storage remains available")
    else()
        message(STATUS "NetWatch6: SQLite storage explicitly disabled")
    endif()
endif()

if(NETWATCH6_WITH_PI)
    find_package(CURL 7.85 REQUIRED)
    target_sources(netwatch6_core PRIVATE src/pi_metrics.cpp src/pi_node_exporter.cpp)
    target_link_libraries(netwatch6_core PRIVATE CURL::libcurl)
    target_compile_definitions(netwatch6_core PUBLIC NETWATCH6_WITH_PI)
endif()

add_executable(netwatch6 src/main.cpp)
target_link_libraries(netwatch6 PRIVATE netwatch6_core)
if(MSVC)
    target_compile_options(netwatch6 PRIVATE /W4 /permissive- /EHsc /utf-8)
else()
    target_compile_options(netwatch6 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(NETWATCH6_WITH_MARIADB)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
        message(FATAL_ERROR "The MariaDB importer uses Linux Unix-socket authentication.")
    endif()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(MARIADB REQUIRED IMPORTED_TARGET libmariadb)
    add_executable(netwatch6-mariadb src/mariadb_sync.cpp)
    target_link_libraries(netwatch6-mariadb PRIVATE netwatch6_core PkgConfig::MARIADB)
    target_compile_options(netwatch6-mariadb PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    install(TARGETS netwatch6-mariadb RUNTIME DESTINATION bin)
endif()

if(NETWATCH6_BUILD_TESTS)
    include(CTest)
    enable_testing()
    add_executable(netwatch6_tests tests/test_main.cpp)
    target_link_libraries(netwatch6_tests PRIVATE netwatch6_core)
    if(MSVC)
        target_compile_options(netwatch6_tests PRIVATE /W4 /permissive- /EHsc /utf-8)
    else()
        target_compile_options(netwatch6_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME netwatch6_tests COMMAND netwatch6_tests)
    set_tests_properties(netwatch6_tests PROPERTIES TIMEOUT 30)
endif()

install(TARGETS netwatch6 RUNTIME DESTINATION bin)
install(DIRECTORY config sql DESTINATION share/netwatch6)
install(DIRECTORY docs DESTINATION share/netwatch6 OPTIONAL)
install(FILES README.md LICENSE DESTINATION share/doc/netwatch6)
