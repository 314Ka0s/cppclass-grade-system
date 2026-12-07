#pragma once

#include <string>

enum class Role {
    Student,
    Teacher,
    Admin
};//角色枚举

struct Account {
    std::string username;
    std::string password;
    Role role;
    bool enabled = true;
};//账号结构体 用户名加密码加角色

class Student {
public:
    std::string username;
    std::string student_id;
    std::string name;
    std::string gender;
    std::string grade;
    std::string class_id;
    std::string contact;
};

struct Grade {
    std::string student_id;
    std::string course_id;
    double score;
};

struct ClassInfo {
    std::string class_id;
    std::string class_name;
};

struct CourseInfo {
    std::string course_id;
    std::string course_name;
    double credits = 0.0;
};
