#pragma once

#include <string>
#include <vector>
#include "Models.h"
#include <filesystem>

class DataStore {

public:

    bool loadAccounts(const std::string& filename,std::vector<Account>& accounts) const;//读取账号文件
    bool loadAccountUsernames(const std::string& filename,std::vector<std::string>& usernames) const;//加载账号用户名
    bool appendLoginRecord(const std::string& username) const;//追加登录记录
    bool appendOperationLog(const std::string& username,Role role,const std::string& operation,const std::string& details) const;//追加操作日志
    bool loadOperationLogs(const std::string& keyword,std::vector<std::string>& records) const;//加载操作日志
    bool clearOperationLogs(const std::string& username) const;//清空操作日志
    bool loadLoginRecords(const std::string& username,std::vector<std::string>& records) const;//加载指定账号的登录记录
    bool loadTeacherClasses(const std::string& username,std::vector<std::string>& class_ids) const;//加载教师管理的班级
    bool checkClassTeacherAssignment(const std::string& class_id,bool& has_teacher) const;//检查班级是否有教师管理
    bool loadStudents(const std::string& filename,std::vector<Student>& students) const;//加载学生信息
    bool saveStudents(const std::vector<Student>& students) const;//保存学生信息
    bool loadGrades(const std::string& filename,std::vector<Grade>& grades) const;//加载成绩信息
    bool saveGrades(const std::vector<Grade>& grades) const;//保存成绩信息
    bool saveAccounts(const std::vector<Account>& accounts) const;//保存账号数据
    bool loadClasses(std::vector<ClassInfo>& classes) const;//加载班级信息
    bool saveClasses(const std::vector<ClassInfo>& classes) const;//保存班级信息
    bool loadCourses(std::vector<CourseInfo>& courses) const;//加载课程信息
    bool saveCourses(const std::vector<CourseInfo>& courses) const;//保存课程信息
};

