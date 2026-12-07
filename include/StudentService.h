#pragma once

#include <vector>
#include "Models.h"

struct GradeSummary {
    std::vector<Grade> grades;
    double total = 0.0;
    double average = 0.0;
};//成绩总结

struct AverageTrial {
    double total = 0.0;
    double average = 0.0;
};

enum class CourseStatus {
    NotRecorded,
    Failed,
    Passed
};

struct CourseProgress {
    std::string course_id;
    std::string course_name;
    double score = 0.0;
    CourseStatus status = CourseStatus::NotRecorded;
};

class StudentService {
public:
    bool getMyProfile(const std::vector<Student>& students,const std::string& username,Student& profile) const;//获取个人信息
    GradeSummary getMyGrades(const std::vector<Grade>& grades,const std::string& student_id) const;//获取成绩总结
    bool calculateGpa(const std::vector<Grade>& my_grades,const std::vector<CourseInfo>& courses,double& gpa) const;//计算GPA
    bool exportMyGrades(const Student& profile,const std::vector<Grade>& grades,const std::string& course_id,std::string& report_path,std::string& error_message) const;//导出成绩
    std::vector<CourseProgress> getMyCourseProgress(const std::vector<CourseInfo>& courses,const std::vector<Grade>& grades,const std::string& student_id) const;//获取各门课程的成绩状态
    bool simulateAverage(const GradeSummary& summary,const std::string& course_id,double new_score,AverageTrial& trial,std::string& error_message) const;//成绩试算
};