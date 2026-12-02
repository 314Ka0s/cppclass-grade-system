#pragma once
#include "DataStore.h"

class GradeService {
public:
    bool addGrade(const DataStore& store, const Grade& new_grade,
                  std::string& error_message) const;//添加成绩
    bool editGrade(const DataStore& store, const Grade& updated_grade,
                   std::string& error_message) const;//编辑成绩
    bool deleteGrade(const DataStore& store, const std::string& student_id,
                     const std::string& course_id, std::string& error_message) const;//删除成绩
};
