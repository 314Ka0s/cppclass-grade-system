#pragma once
#include <cstddef>
#include "DataStore.h"
#include "GradeService.h"

struct ClassCourseStatistics {
    int graded_count = 0;
    int pass_count = 0;
    int fail_count = 0;
    double average = 0.0;
    double highest = 0.0;
    double lowest = 0.0;
    double pass_rate = 0.0;
    int score_bands[5] = {};
};

struct FollowUpEntry {
    std::string student_id;
    std::string name;
    bool has_score = false;
    double score = 0.0;
};

struct GradeImpactPreview {
    double old_score = 0.0;
    int rank_before = 0;
    int rank_after = 0;
    int graded_count = 0;
    double pass_rate_before = 0.0;
    double pass_rate_after = 0.0;
};

class TeacherService {

public:
    bool getMyStudents(const DataStore& store, const std::string& username,std::vector<Student>& my_students,std::string& error_message) const;//获取教师管理的学生
    bool searchMyStudents(const DataStore& store, const std::string& username,const std::string& keyword,std::vector<Student>& matches,std::string& error_message) const;//搜索教师管理的学生
    bool editMyStudent(const DataStore& store, const std::string& username,const Student& changes,std::string& error_message) const;//编辑教师管理的学生
    bool addStudentGrade(const DataStore& store, const std::string& username,const Grade& new_grade,std::string& error_message) const;//添加教师管理的学生成绩
    bool editStudentGrade(const DataStore& store, const std::string& username,const Grade& updated_grade,std::string& error_message) const;//编辑教师管理的学生成绩

    bool getClassCourseStatistics(const DataStore& store, const std::string& username,const std::string& class_id,const std::string& course_id,ClassCourseStatistics& stats,std::string& error_message) const;//获取教师管理的课程成绩统计

    bool getMyClassRanking(const DataStore& store, const std::string& username,const std::string& class_id,RankingMetric metric,const std::string& course_id,bool ascending,std::vector<RankingEntry>& ranking,std::string& error_message) const;//获取教师管理的班级排名

    bool exportClassReports(const DataStore& store, const std::string& username,const std::string& class_id,std::string& report_path,std::string& error_message) const;//导出班级成绩报告

    bool importClassGrades(const DataStore& store, const std::string& username,const std::string& class_id,const std::string& filename,std::size_t& imported_count,std::string& error_message) const;//批量导入班级成绩

    bool getClassFollowUp(const DataStore& store, const std::string& username,const std::string& class_id,const std::string& course_id,std::vector<FollowUpEntry>& entries,std::string& error_message) const;//获取班级成绩跟进

    bool exportClassFollowUp(const std::string& class_id,const std::string& course_id,const std::vector<FollowUpEntry>& entries,std::string& report_path,std::string& error_message) const;//导出班级成绩跟进报告

    bool previewGradeImpact(const DataStore& store, const std::string& username,const std::string& class_id,const Grade& updated_grade,GradeImpactPreview& preview,std::string& error_message) const;//预览成绩变动对班级的影响

    bool applyGradeImpact(const DataStore& store, const std::string& username,const std::string& class_id,const Grade& updated_grade,const GradeImpactPreview& preview,std::string& error_message) const;//校验预演结果后保存新成绩

    bool exportClassCharts(const DataStore& store, const std::string& username,const std::string& class_id,const std::string& course_id,std::string& chart_path,std::string& error_message) const;//导出班级成绩图表，实现在 TeacherCharts.cpp

private:
    bool checkStudentInMyClasses(const DataStore& store, const std::string& username,const std::string& student_id,std::string& error_message) const;//检查学生是否在教师管理的班级中
};
