cmake_minimum_required(VERSION 3.16)
project(StudentGradeManagerQt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The console project lives in the repository root; this target reuses its
# service layer and data files without changing any of them.
set(GRADE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_library(grade_core_qt STATIC
    ${GRADE_ROOT}/src/AuthService.cpp
    ${GRADE_ROOT}/src/DataStore.cpp
    ${GRADE_ROOT}/src/StudentService.cpp
    ${GRADE_ROOT}/src/AdminService.cpp
    ${GRADE_ROOT}/src/GradeService.cpp
    ${GRADE_ROOT}/src/TeacherService.cpp
    ${GRADE_ROOT}/src/TeacherCharts.cpp
    ${GRADE_ROOT}/src/BackupService.cpp
    src/RoleMenus.cpp
)
target_include_directories(grade_core_qt PUBLIC
    ${GRADE_ROOT}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(grade_gui WIN32 src/qt_main.cpp src/QtMenu.cpp)
target_link_libraries(grade_gui PRIVATE grade_core_qt Qt6::Widgets)
target_compile_definitions(grade_gui PRIVATE GRADE_SOURCE_DIRECTORY="${GRADE_ROOT}")
if(MSVC)
    target_compile_options(grade_gui PRIVATE /utf-8)
endif()
