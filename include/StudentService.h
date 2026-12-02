#pragma once

#include <vector>
#include "Models.h"

struct GradeSummary {
    std::vector<Grade> grades;
    double total = 0.0;
    double average = 0.0;
};//成绩总结

class StudentService {
public:
    bool getMyProfile(const std::vector<Student>& students,const std::string& username,Student& profile) const;//获取个人信息
    GradeSummary getMyGrades(const std::vector<Grade>& grades,const std::string& student_id) const;//获取成绩总结
};