#pragma once

#include <string>
#include <vector>
#include "Models.h"
#include <filesystem>

class DataStore {

public:

    bool loadAccounts(const std::string& filename,std::vector<Account>& accounts) const;//读取账号文件
    bool appendLoginRecord(const std::string& username) const;//追加登录记录
    bool loadLoginRecords(const std::string& username,std::vector<std::string>& records) const;//加载取特定人的登录记录
    bool loadTeacherClasses(const std::string& username,
    std::vector<std::string>& class_ids) const;//加载教师管理的班级
    bool checkClassTeacherAssignment(const std::string& class_id, bool& has_teacher) const;//检查班级是否有教师管理
    bool loadStudents(const std::string& filename,std::vector<Student>& students) const;//加载学生信息
    bool loadGrades(const std::string& filename,std::vector<Grade>& grades) const;//加载成绩信息
    bool saveGrades(const std::vector<Grade>& grades) const;//保存成绩信息
    bool saveAccounts(const std::vector<Account>& accounts) const;//保存账号操作
    bool loadClasses(std::vector<ClassInfo>& classes) const;//加载班级信息
    bool saveClasses(const std::vector<ClassInfo>& classes) const;//保存班级信息
    bool loadCourses(std::vector<CourseInfo>& courses) const;//加载课程信息
    bool saveCourses(const std::vector<CourseInfo>& courses) const;//保存课程信息
    bool saveStudents(const std::vector<Student>& students) const;//保存学生信息
};

