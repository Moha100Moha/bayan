cd C:\Users\Mohammed\Downloads\bayan\bayan
@'
cmake_minimum_required(VERSION 3.16)
project(bayan VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Boost REQUIRED COMPONENTS program_options filesystem)
find_package(Boost QUIET COMPONENTS regex)

add_executable(bayan src/main.cpp)
target_include_directories(bayan PRIVATE include)
target_link_libraries(bayan PRIVATE Boost::program_options Boost::filesystem)
if(TARGET Boost::regex)
  target_link_libraries(bayan PRIVATE Boost::regex)
endif()

if(MSVC)
  target_compile_options(bayan PRIVATE /W4)
else()
  target_compile_options(bayan PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS bayan RUNTIME DESTINATION bin)
install(FILES README.md DESTINATION share/doc/bayan)

if(WIN32)
  set(CPACK_GENERATOR ZIP)
else()
  set(CPACK_GENERATOR TGZ)
endif()
set(CPACK_PACKAGE_NAME bayan)
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
include(CPack)
'@ | Set-Content -Path CMakeLists.txt -Encoding ascii