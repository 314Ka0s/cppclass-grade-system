#pragma once
#include "DataStore.h"

enum class RankingMetric {
    Total,
    Average,
    Course
};

struct RankingEntry {
    std::string student_id;
    double score;
    int rank = 0;
};

class GradeService {
public:
    std::vector<RankingEntry> getClassRanking(const std::vector<Student>& students,const std::vector<Grade>& grades,const std::string& class_id,RankingMetric metric,const std::string& course_id = "") const;//获取班级排名

    int findStudentRank(const std::vector<RankingEntry>& ranking,const std::string& student_id) const;//查找学生排名

    bool addGrade(const DataStore& store, const Grade& new_grade,std::string& error_message) const;//添加成绩
    bool editGrade(const DataStore& store, const Grade& updated_grade,std::string& error_message) const;//编辑成绩
    bool deleteGrade(const DataStore& store, const std::string& student_id,const std::string& course_id,std::string& error_message) const;//删除成绩
};
