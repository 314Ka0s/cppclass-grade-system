#pragma once
#include "DataStore.h"

class AdminService {

public:
    bool addClass(const DataStore& store, const ClassInfo& new_class,std::string& error_message) const;//添加班级信息
    bool renameClass(const DataStore& store,
                 const std::string& class_id,
                 const std::string& new_name,
                 std::string& error_message) const;//重命名班级
    bool deleteClass(const DataStore& store,
                 const std::string& class_id,
                 std::string& error_message) const;//删除班级
    bool addCourse(const DataStore& store, const CourseInfo& new_course,
               std::string& error_message) const;//添加课程信息
    bool renameCourse(const DataStore& store,
                  const std::string& course_id,
                  const std::string& new_name,
                  std::string& error_message) const;//重命名课程
    bool deleteCourse(const DataStore& store,
                  const std::string& course_id,
                  std::string& error_message) const;//删除课程
    bool addStudent(const DataStore& store, const Student& new_student,
                std::string& error_message) const;//添加学生信息
    bool editStudent(const DataStore& store, const Student& changes,
                 std::string& error_message) const;//编辑学生信息
    bool deleteStudent(const DataStore& store,
                   const std::string& student_id,
                   std::string& error_message) const;//删除学生信息

};