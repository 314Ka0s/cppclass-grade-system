#pragma once
#include "DataStore.h"

struct ClassCourseStatistics {
    int graded_count = 0;
    int pass_count = 0;
    int fail_count = 0;
    double average = 0.0;
    double highest = 0.0;
    double lowest = 0.0;
    double pass_rate = 0.0;
};

class TeacherService {

public:
    bool getMyStudents(const DataStore& store, const std::string& username,std::vector<Student>& my_students,std::string& error_message) const;//获取教师管理的学生
    bool searchMyStudents(const DataStore& store, const std::string& username,const std::string& keyword, std::vector<Student>& matches,std::string& error_message) const;//搜索教师管理的学生
    bool editMyStudent(const DataStore& store, const std::string& username, const Student& changes, std::string& error_message) const;//编辑教师管理的学生
    bool addStudentGrade(const DataStore& store, const std::string& username,const Grade& new_grade, std::string& error_message) const;//添加教师管理的学生成绩
    bool editStudentGrade(const DataStore& store, const std::string& username,const Grade& updated_grade, std::string& error_message) const;//编辑教师管理的学生成绩

    bool getClassCourseStatistics(const DataStore& store, const std::string& username,const std::string& class_id, const std::string& course_id,ClassCourseStatistics& stats, std::string& error_message)const;//获取教师管理的课程成绩统计

private:
    bool checkStudentInMyClasses(const DataStore& store, const std::string& username, const std::string& student_id, std::string& error_message) const;//检查学生是否在教师管理的课程中
};
