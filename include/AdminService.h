#pragma once
#include "DataStore.h"

class AdminService {

public:
    bool addStudent(const DataStore& store, const Student& new_student,std::string& error_message) const;//添加学生信息
    bool editStudent(const DataStore& store, const Student& changes,std::string& error_message) const;//编辑学生信息
    bool deleteStudent(const DataStore& store, const std::string& student_id,std::string& error_message) const;//删除学生信息

    bool addClass(const DataStore& store, const ClassInfo& new_class,std::string& error_message) const;//添加班级信息
    bool renameClass(const DataStore& store, const std::string& class_id,const std::string& new_name,std::string& error_message) const;//重命名班级
    bool deleteClass(const DataStore& store, const std::string& class_id,std::string& error_message) const;//删除班级

    bool addCourse(const DataStore& store, const CourseInfo& new_course,std::string& error_message) const;//添加课程信息
    bool editCourse(const DataStore& store, const CourseInfo& changes,std::string& error_message) const;//编辑课程信息
    bool deleteCourse(const DataStore& store, const std::string& course_id,std::string& error_message) const;//删除课程

    bool disableAccount(const DataStore& store, const std::string& username,std::string& error_message) const;//禁用账号
    bool resetPassword(const DataStore& store, const std::string& username,const std::string& new_password,std::string& error_message) const;//重置密码
    bool addAccount(const DataStore& store, const Account& new_account,std::string& error_message) const;//新增单个账号
    bool addAccountsFromFile(const DataStore& store, const std::string& filename,std::string& error_message) const;//从文件批量添加账号
    bool deleteAccount(const DataStore& store, const std::string& username,std::string& error_message) const;//删除单个账号
    bool deleteAccountsFromFile(const DataStore& store, const std::string& filename,std::string& error_message) const;//从文件批量删除账号
    bool disableAccountsFromFile(const DataStore& store, const std::string& filename,std::string& error_message) const;//从文件批量禁用账号

    bool searchOperationLogs(const DataStore& store, const std::string& actor,const std::string& keyword,std::vector<std::string>& records,std::string& error_message) const;//搜索操作日志
    bool exportOperationLogs(const DataStore& store, const std::string& actor,const std::string& keyword,std::string& report_path,std::string& error_message) const;//导出操作日志
    bool clearOperationLogs(const DataStore& store, const std::string& actor,std::string& error_message) const;//清空操作日志
};