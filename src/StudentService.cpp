#include "StudentService.h"

#include <filesystem>
#include <fstream>
#include <iomanip>

using namespace std;

bool StudentService::getMyProfile(const vector<Student>& students,const string& username,Student& profile) const {


    for (const Student& student : students) {
        if (student.username == username) {
            profile = student;
            return true;
        }
    }

    return false;
}//获取个人信息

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
}//获取成绩总结

static double scoreToGradePoint(double score) {
    if (score >= 90.0) return 4.0;
    if (score >= 85.0) return 3.7;
    if (score >= 81.0) return 3.3;
    if (score >= 78.0) return 3.0;
    if (score >= 75.0) return 2.7;
    if (score >= 71.0) return 2.3;
    if (score >= 68.0) return 2.0;
    if (score >= 65.0) return 1.7;
    if (score >= 61.0) return 1.3;
    if (score >= 60.0) return 1.0;
    return 0.0;
}

bool StudentService::calculateGpa(const vector<Grade>& my_grades,const vector<CourseInfo>& courses,double& gpa) const {
                                    
    double weighted_points = 0.0;
    double total_credits = 0.0;

    for (const Grade& grade : my_grades) {
        double credits = 0.0;
        for (const CourseInfo& course : courses) {
            if (course.course_id == grade.course_id) {
                credits = course.credits;
                break;
            }
        }

        if (credits <= 0.0) {
            return false;
        }

        weighted_points += scoreToGradePoint(grade.score) * credits;
        total_credits += credits;
    }

    if (total_credits == 0.0) {
        return false;
    }
    gpa = weighted_points / total_credits;
    return true;
}

bool StudentService::exportMyGrades(const Student& profile,const vector<Grade>& grades,const string& course_id,string& report_path,string& error_message) const {
    GradeSummary summary = getMyGrades(grades, profile.student_id);
    vector<Grade> selected_grades;
    for (const Grade& grade : summary.grades) {
        if (course_id.empty() || grade.course_id == course_id) {
            selected_grades.push_back(grade);
        }
    }

    if (selected_grades.empty()) {
        error_message = course_id.empty() ? "No grades to export." : "No grade recorded for this course.";
        return false;
    }

    const filesystem::path export_folder = "exports/student";
    error_code error;
    filesystem::create_directories(export_folder, error);
    if (error) {
        error_message = "Could not create the export folder.";
        return false;
    }

    int report_number = 1;
    filesystem::path report_folder = export_folder / "report_1";
    while (!filesystem::create_directory(report_folder, error)) {
        if (error) {
            error_message = "Could not create a report folder.";
            return false;
        }

        ++report_number;
        report_folder = export_folder / ("report_" + to_string(report_number));
    }

    const filesystem::path filename = report_folder / "grades.txt";
    ofstream output(filename);
    output << "Student grade report\n"
           << "Student ID: " << profile.student_id << '\n'
           << "Name: " << profile.name << "\n\n"
           << "Course ID | Score\n" << fixed << setprecision(2);

    for (const Grade& grade : selected_grades) {
        output << grade.course_id << " | " << grade.score << '\n';
    }

    if (course_id.empty()) {
        output << "\nTotal: " << summary.total << '\n'
               << "Average: " << summary.average << '\n';
    }

    output.close();
    if (!output) {
        filesystem::remove(filename, error);
        filesystem::remove(report_folder, error);
        error_message = "Could not write the grade report.";
        return false;
    }

    report_path = filename.generic_string();
    return true;
}

vector<CourseProgress> StudentService::getMyCourseProgress(const vector<CourseInfo>& courses,const vector<Grade>& grades,const string& student_id) const {
    GradeSummary summary = getMyGrades(grades, student_id);
    vector<CourseProgress> progress;

    for (const CourseInfo& course : courses) {
        CourseProgress item;
        item.course_id = course.course_id;
        item.course_name = course.course_name;

        for (const Grade& grade : summary.grades) {
            if (grade.course_id == course.course_id) {
                item.score = grade.score;
                if (grade.score >= 60.0) {
                    item.status = CourseStatus::Passed;
                } else {
                    item.status = CourseStatus::Failed;
                }
                break;
            }
        }

        progress.push_back(item);
    }

    return progress;
}

bool StudentService::simulateAverage(const GradeSummary& summary,const string& course_id,double new_score,AverageTrial& trial,string& error_message) const {
    if (!(new_score >= 0.0 && new_score <= 100.0)) {
        error_message = "Score must be between 0 and 100.";
        return false;
    }

    bool found = false;
    double old_score = 0.0;
    for (const Grade& grade : summary.grades) {
        if (grade.course_id == course_id) {
            if (found) {
                error_message = "Multiple grades found for this course.";
                return false;
            }

            old_score = grade.score;
            found = true;
        }
    }

    if (!found) {
        error_message = "No grade recorded for this course.";
        return false;
    }

    trial.total = summary.total - old_score + new_score;
    trial.average = trial.total / summary.grades.size();
    return true;
}
