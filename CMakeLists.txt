cmake_minimum_required(VERSION 3.15)
project(AmbulanceDispatch LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_executable(ambulance_dispatch main.cpp)
enable_testing()
add_executable(dispatch_tests tests/dispatch_tests.cpp)
add_test(NAME dispatch_tests COMMAND dispatch_tests)

# On Windows, unmanifested 32-bit binaries containing "patch" in the name
# can be mistaken for installers. Neither executable needs administrator rights.
if(MINGW)
  enable_language(RC)
  foreach(target ambulance_dispatch dispatch_tests)
    target_sources(${target} PRIVATE windows/app.rc)
    target_include_directories(${target} PRIVATE windows)
  endforeach()
endif()
