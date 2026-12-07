cmake_minimum_required(VERSION 3.16)
project(StudentGradeManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(grade_core STATIC src/AuthService.cpp src/DataStore.cpp src/StudentService.cpp src/AdminService.cpp src/GradeService.cpp src/TeacherService.cpp src/TeacherCharts.cpp src/BackupService.cpp)
target_include_directories(grade_core PUBLIC include)

add_executable(grade_cli src/main.cpp)
target_link_libraries(grade_cli PRIVATE grade_core)