#include "StudentService.h"

using namespace std;

bool StudentService::getMyProfile(const vector<Student>& students,const string& username,Student& profile) const {


    for (const Student& student : students) {
        if (student.username == username) {
            profile = student;
            return true;
        }
    }

    return false;
}//获得个人信息

GradeSummary StudentService::getMyGrades(const vector<Grade>& grades,const string& student_id) const {
    GradeSummary summary;

    for (const Grade& grade : grades) {
        if (grade.student_id == student_id) {
            summary.grades.push_back(grade);
            summary.total += grade.score;
        }
    }

    if (!summary.grades.empty()) {
        summary.average = summary.total / summary.grades.size();
    }

    return summary;
}//获得成绩总结
