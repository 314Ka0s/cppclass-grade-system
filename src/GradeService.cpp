#include "GradeService.h"

#include <algorithm>
#include <cmath>
#include <map>

using namespace std;

struct RankingScores {
    double total = 0.0;
    int count = 0;
};

static bool hasHigherScore(const RankingEntry& first, const RankingEntry& second) {
    return first.score > second.score;
}

vector<RankingEntry> GradeService::getClassRanking(const vector<Student>& students,const vector<Grade>& grades,const string& class_id,RankingMetric metric,const string& course_id) const {
    
    map<string, RankingScores> scores_by_student;
    for (const Grade& grade : grades) {
        if (metric == RankingMetric::Course && grade.course_id != course_id) {
            continue;
        }

        RankingScores& scores = scores_by_student[grade.student_id];
        scores.total += grade.score;
        ++scores.count;
    }

    vector<RankingEntry> ranking;
    for (const Student& student : students) {
        if (student.class_id != class_id || scores_by_student.count(student.student_id) == 0) {
            continue;
        }

        const RankingScores& scores = scores_by_student.at(student.student_id);
        double score = scores.total;
        if (metric == RankingMetric::Average) {
            score = scores.total / scores.count;
        }
        ranking.push_back({student.student_id, round(score * 100.0) / 100.0, 0});
    }

    stable_sort(ranking.begin(), ranking.end(), hasHigherScore);

    int position = 0;
    int rank = 0;
    double previous_score = -1.0;
    for (RankingEntry& entry : ranking) {
        ++position;
        if (entry.score != previous_score) {
            rank = position;
            previous_score = entry.score;
        }
        entry.rank = rank;
    }

    return ranking;
}

int GradeService::findStudentRank(const vector<RankingEntry>& ranking,const string& student_id) const {
    for (const RankingEntry& entry : ranking) {
        if (entry.student_id == student_id) {
            return entry.rank;
        }
    }
    return 0;
}

bool GradeService::addGrade(const DataStore& store, const Grade& new_grade,string& error_message) const {
    if (!(new_grade.score >= 0 && new_grade.score <= 100)) {
        error_message = "Score must be between 0 and 100.";
        return false;
    }

    vector<Student> students;
    if (!store.loadStudents("data/students.txt", students)) {
        error_message = "Could not load student profiles.";
        return false;
    }

    bool student_found = false;
    for (const Student& student : students) {
        if (student.student_id == new_grade.student_id) {
            student_found = true;
            break;
        }
    }
    if (!student_found) {
        error_message = "Student ID not found.";
        return false;
    }

    vector<CourseInfo> courses;
    if (!store.loadCourses(courses)) {
        error_message = "Could not load courses.";
        return false;
    }

    bool course_found = false;
    for (const CourseInfo& course : courses) {
        if (course.course_id == new_grade.course_id) {
            course_found = true;
            break;
        }
    }
    if (!course_found) {
        error_message = "Course ID not found.";
        return false;
    }

    vector<Grade> grades;
    if (!store.loadGrades("data/grades.txt", grades)) {
        error_message = "Could not load grades.";
        return false;
    }

    for (const Grade& grade : grades) {
        if (grade.student_id == new_grade.student_id &&
            grade.course_id == new_grade.course_id) {
            error_message = "A grade already exists for this student and course.";
            return false;
        }
    }

    grades.push_back(new_grade);
    if (!store.saveGrades(grades)) {
        error_message = "Could not save grades.";
        return false;
    }

    return true;
}

bool GradeService::editGrade(const DataStore& store, const Grade& updated_grade,string& error_message) const {
    if (!(updated_grade.score >= 0 && updated_grade.score <= 100)) {
        error_message = "Score must be between 0 and 100.";
        return false;
    }

    vector<Grade> grades;
    if (!store.loadGrades("data/grades.txt", grades)) {
        error_message = "Could not load grades.";
        return false;
    }

    bool grade_found = false;
    for (Grade& grade : grades) {
        if (grade.student_id != updated_grade.student_id ||
            grade.course_id != updated_grade.course_id) {
            continue;
        }

        if (grade_found) {
            error_message = "Multiple grades found for this student and course.";
            return false;
        }

        grade.score = updated_grade.score;
        grade_found = true;
    }

    if (!grade_found) {
        error_message = "Grade not found.";
        return false;
    }

    if (!store.saveGrades(grades)) {
        error_message = "Could not save grades.";
        return false;
    }

    return true;
}

bool GradeService::deleteGrade(const DataStore& store, const string& student_id,const string& course_id,string& error_message) const {
    vector<Grade> grades;
    if (!store.loadGrades("data/grades.txt", grades)) {
        error_message = "Could not load grades.";
        return false;
    }

    size_t grade_index = grades.size();
    for (size_t i = 0; i < grades.size(); ++i) {
        const Grade& grade = grades[i];
        if (grade.student_id != student_id || grade.course_id != course_id) {
            continue;
        }

        if (grade_index != grades.size()) {
            error_message = "Multiple grades found for this student and course.";
            return false;
        }
        grade_index = i;
    }

    if (grade_index == grades.size()) {
        error_message = "Grade not found.";
        return false;
    }

    grades.erase(grades.begin() + grade_index);
    if (!store.saveGrades(grades)) {
        error_message = "Could not save grades.";
        return false;
    }

    return true;
}
