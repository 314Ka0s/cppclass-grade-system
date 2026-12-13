#include "TeacherService.h"
#include "GradeService.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include "StudentService.h"

using namespace std;

bool TeacherService::getMyStudents(const DataStore& store, const string& username,vector<Student>& my_students,string& error_message) const {

    vector<string> class_ids;
    if (!store.loadTeacherClasses(username, class_ids)) {
        error_message = "Could not load teacher class assignments.";
        return false;
    }
    if (class_ids.empty()) {
        error_message = "No class assigned to this teacher.";
        return false;
    }

    vector<Student> students;
    if (!store.loadStudents("data/students.txt", students)) {
        error_message = "Could not load student profiles.";
        return false;
    }

    my_students.clear();
    for (const Student& student : students) {
        for (const string& class_id : class_ids) {
            if (student.class_id == class_id) {
                my_students.push_back(student);
                break;
            }
        }
    }

    return true;
}

static string toLowerAscii(string text) {

    for (char& letter : text) {
        if (letter >= 'A' && letter <= 'Z') {
            letter = 'a' + (letter - 'A');
        }
    }

    return text;
}

bool TeacherService::searchMyStudents(const DataStore& store, const string& username,const string& keyword,vector<Student>& matches,string& error_message) const {

    if (keyword.empty()) {
        error_message = "Enter a name or student ID keyword.";
        return false;
    }

    vector<Student> my_students;
    if (!getMyStudents(store, username, my_students, error_message)) {
        return false;
    }

    const string lower_keyword = toLowerAscii(keyword);

    matches.clear();
    for (const Student& student : my_students) {
        const string lower_name = toLowerAscii(student.name);
        const string lower_id = toLowerAscii(student.student_id);

        if (lower_name.find(lower_keyword) != string::npos ||
            lower_id.find(lower_keyword) != string::npos) {
            matches.push_back(student);//姓名或学号包含关键字时，将学生加入结果
        }
    }

    return true;
}

bool TeacherService::editMyStudent(const DataStore& store, const string& username,const Student& changes,string& error_message) const {
    vector<string> class_ids;
    if (!store.loadTeacherClasses(username, class_ids)) {
        error_message = "Could not load teacher class assignments.";
        return false;
    }
    if (class_ids.empty()) {
        error_message = "No class assigned to this teacher.";
        return false;
    }

    vector<Student> students;
    if (!store.loadStudents("data/students.txt", students)) {
        error_message = "Could not load student profiles.";
        return false;
    }

    const string fields[] = {changes.name, changes.gender, changes.grade, changes.contact};
    for (const string& field : fields) {
        if (field.find_first_of(" \t\r\n\v\f") != string::npos) {
            error_message = "Enter updated fields without spaces.";
            return false;
        }
    }

    for (Student& student : students) {
        if (student.student_id != changes.student_id ||
            find(class_ids.begin(), class_ids.end(), student.class_id) == class_ids.end()) {
            continue;
        }

        if (!changes.name.empty()) {
            student.name = changes.name;
        }
        if (!changes.gender.empty()) {
            student.gender = changes.gender;
        }
        if (!changes.grade.empty()) {
            student.grade = changes.grade;
        }
        if (!changes.contact.empty()) {
            student.contact = changes.contact;
        }

        if (!store.saveStudents(students)) {
            error_message = "Could not save student profiles.";
            return false;
        }
        return true;
    }

    error_message = "Student not found in your classes.";
    return false;
}

bool TeacherService::addStudentGrade(const DataStore& store, const string& username,const Grade& new_grade,string& error_message) const {

    if (!checkStudentInMyClasses(store, username, new_grade.student_id, error_message)) {
        return false;
    }

    GradeService grade_service;
    return grade_service.addGrade(store, new_grade, error_message);
}

bool TeacherService::editStudentGrade(const DataStore& store, const string& username,const Grade& updated_grade,string& error_message) const {
    if (!checkStudentInMyClasses(store, username, updated_grade.student_id, error_message)) {
        return false;
    }

    GradeService grade_service;
    return grade_service.editGrade(store, updated_grade, error_message);
}

static bool calculateCourseStatistics(const vector<Student>& students, const vector<Grade>& grades,
                                      const string& class_id, const string& course_id,
                                      ClassCourseStatistics& stats, string& error_message) {
    ClassCourseStatistics result;
    const double score_boundaries[] = {60.0, 70.0, 80.0, 90.0};
    double total = 0.0;
    for (const Student& student : students) {
        if (student.class_id != class_id) {
            continue;
        }

        bool grade_found = false;
        for (const Grade& grade : grades) {
            if (grade.student_id != student.student_id || grade.course_id != course_id) {
                continue;
            }
            if (grade_found) {
                error_message = "Multiple grades found for student " + student.student_id + ".";
                return false;
            }
            grade_found = true;

            if (result.graded_count == 0) {
                result.highest = grade.score;
                result.lowest = grade.score;
            }
            result.highest = max(result.highest, grade.score);
            result.lowest = min(result.lowest, grade.score);
            total += grade.score;
            ++result.graded_count;
            int band = 0;
            for (double boundary : score_boundaries) {
                if (grade.score >= boundary) {
                    ++band;
                }
            }
            ++result.score_bands[band];
            if (grade.score >= 60) {
                ++result.pass_count;
            } else {
                ++result.fail_count;
            }
        }
    }

    if (result.graded_count > 0) {
        result.average = total / result.graded_count;
        result.pass_rate = 100.0 * result.pass_count / result.graded_count;
    }
    stats = result;
    return true;
}

bool TeacherService::getClassCourseStatistics(const DataStore& store, const string& username,const string& class_id,const string& course_id,ClassCourseStatistics& stats,string& error_message) const {
    
    vector<string> class_ids;
    if (!store.loadTeacherClasses(username, class_ids)) {
        error_message = "Could not load teacher class assignments.";
        return false;
    }
    if (find(class_ids.begin(), class_ids.end(), class_id) == class_ids.end()) {
        error_message = "Class not assigned to this teacher.";
        return false;
    }

    vector<CourseInfo> courses;
    if (!store.loadCourses(courses)) {
        error_message = "Could not load courses.";
        return false;
    }
    bool course_found = false;
    for (const CourseInfo& course : courses) {
        if (course.course_id == course_id) {
            course_found = true;
            break;
        }
    }
    if (!course_found) {
        error_message = "Course ID not found.";
        return false;
    }

    vector<Student> students;
    vector<Grade> grades;
    if (!store.loadStudents("data/students.txt", students) ||
        !store.loadGrades("data/grades.txt", grades)) {
        error_message = "Could not load students or grades.";
        return false;
    }

    return calculateCourseStatistics(students, grades, class_id, course_id, stats, error_message);
}

bool TeacherService::getMyClassRanking(const DataStore& store, const string& username,const string& class_id,RankingMetric metric,const string& course_id,bool ascending,vector<RankingEntry>& ranking,string& error_message) const {
    vector<string> class_ids;
    if (!store.loadTeacherClasses(username, class_ids)) {
        error_message = "Could not load teacher class assignments.";
        return false;
    }
    if (find(class_ids.begin(), class_ids.end(), class_id) == class_ids.end()) {
        error_message = "Class not assigned to this teacher.";
        return false;
    }

    if (metric == RankingMetric::Course) {
        vector<CourseInfo> courses;
        if (!store.loadCourses(courses)) {
            error_message = "Could not load courses.";
            return false;
        }

        bool course_found = false;
        for (const CourseInfo& course : courses) {
            if (course.course_id == course_id) {
                course_found = true;
                break;
            }
        }
        if (!course_found) {
            error_message = "Course ID not found.";
            return false;
        }
    }

    vector<Student> students;
    vector<Grade> grades;
    if (!store.loadStudents("data/students.txt", students) ||
        !store.loadGrades("data/grades.txt", grades)) {
        error_message = "Could not load students or grades.";
        return false;
    }

    GradeService grade_service;
    ranking = grade_service.getClassRanking(students, grades, class_id, metric, course_id);
    if (ascending) {
        reverse(ranking.begin(), ranking.end());
    }
    return true;
}

static void writeRankings(ostream& report, const string& title, const vector<RankingEntry>& ranking) {
    report << '\n' << title << '\n'
           << "Rank | Student ID | Score\n";
    for (const RankingEntry& entry : ranking) {
        report << entry.rank << " | " << entry.student_id << " | " << entry.score << '\n';
    }
}

bool TeacherService::exportClassReports(const DataStore& store, const string& username,const string& class_id,string& report_path,string& error_message) const {
    vector<string> class_ids;
    if (!store.loadTeacherClasses(username, class_ids)) {
        error_message = "Could not load teacher class assignments.";
        return false;
    }
    if (find(class_ids.begin(), class_ids.end(), class_id) == class_ids.end()) {
        error_message = "Class not assigned to this teacher.";
        return false;
    }

    vector<Student> students;
    vector<CourseInfo> courses;
    vector<Grade> grades;
    if (!store.loadStudents("data/students.txt", students) ||
        !store.loadCourses(courses) ||
        !store.loadGrades("data/grades.txt", grades)) {
        error_message = "Could not load students, courses or grades.";
        return false;
    }

    vector<Student> class_students;
    for (const Student& student : students) {
        if (student.class_id == class_id) {
            class_students.push_back(student);
        }
    }

    ostringstream roster_report;
    roster_report << "Class: " << class_id << '\n'
                  << "Student ID | Name | Gender | Grade | Contact\n";

    ostringstream grade_report;
    grade_report << "Class: " << class_id << '\n'
                 << "Student ID | Name" << fixed << setprecision(2);
    for (const CourseInfo& course : courses) {
        grade_report << " | " << course.course_id;
    }
    grade_report << " | Total | Average\n";

    StudentService student_service;
    for (const Student& student : class_students) {
        roster_report << student.student_id << " | " << student.name << " | " << student.gender
                      << " | " << student.grade << " | " << student.contact << '\n';

        GradeSummary summary = student_service.getMyGrades(grades, student.student_id);
        grade_report << student.student_id << " | " << student.name;
        for (const CourseInfo& course : courses) {
            bool recorded = false;
            for (const Grade& grade : summary.grades) {
                if (grade.course_id == course.course_id) {
                    grade_report << " | " << grade.score;
                    recorded = true;
                    break;
                }
            }
            if (!recorded) {
                grade_report << " | -";
            }
        }
        if (summary.grades.empty()) {
            grade_report << " | - | -\n";
        } else {
            grade_report << " | " << summary.total << " | " << summary.average << '\n';
        }
    }

    GradeService grade_service;
    ostringstream ranking_report;
    ranking_report << "Class: " << class_id << '\n' << fixed << setprecision(2);
    writeRankings(ranking_report, "Total ranking",
                  grade_service.getClassRanking(class_students, grades, class_id, RankingMetric::Total));
    writeRankings(ranking_report, "Average ranking",
                  grade_service.getClassRanking(class_students, grades, class_id, RankingMetric::Average));

    ostringstream statistics_report;
    statistics_report << "Class: " << class_id << '\n' << fixed << setprecision(2)
                      << "Course ID | Course name | Graded | Average | Highest | Lowest | Passed | Failed | Pass rate\n";
    for (const CourseInfo& course : courses) {
        ClassCourseStatistics stats;
        if (!calculateCourseStatistics(class_students, grades, class_id, course.course_id,
                                       stats, error_message)) {
            return false;
        }

        writeRankings(ranking_report, course.course_id + " ranking",
                      grade_service.getClassRanking(class_students, grades, class_id,
                                                    RankingMetric::Course, course.course_id));

        statistics_report << course.course_id << " | " << course.course_name << " | " << stats.graded_count;
        if (stats.graded_count == 0) {
            statistics_report << " | - | - | - | 0 | 0 | -\n";
        } else {
            statistics_report << " | " << stats.average << " | " << stats.highest << " | " << stats.lowest
                              << " | " << stats.pass_count << " | " << stats.fail_count
                              << " | " << stats.pass_rate << "%\n";
        }
    }

    struct ReportFile {
        string filename;
        string contents;
    };
    const ReportFile reports[] = {
        {"students.txt", roster_report.str()},
        {"grades.txt", grade_report.str()},
        {"rankings.txt", ranking_report.str()},
        {"statistics.txt", statistics_report.str()}
    };

    const filesystem::path export_folder = "exports/teacher";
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

    for (const ReportFile& report : reports) {
        ofstream output(report_folder / report.filename);
        output << report.contents;
        output.close();
        if (!output) {
            for (const ReportFile& file : reports) {
                filesystem::remove(report_folder / file.filename, error);
            }
            filesystem::remove(report_folder, error);
            error_message = "Could not write class reports.";
            return false;
        }
    }

    report_path = report_folder.generic_string();
    return true;
}

bool TeacherService::importClassGrades(const DataStore& store, const string& username,const string& class_id,const string& filename,size_t& imported_count,string& error_message) const {
    
    imported_count = 0;

    vector<string> class_ids;
    if (!store.loadTeacherClasses(username, class_ids)) {
        error_message = "Could not load teacher class assignments.";
        return false;
    }
    if (find(class_ids.begin(), class_ids.end(), class_id) == class_ids.end()) {
        error_message = "Class not assigned to this teacher.";
        return false;
    }

    vector<Grade> incoming_grades;
    if (!store.loadGrades(filename, incoming_grades)) {
        error_message = "Could not read the import file. Use: student_id course_id score (0-100).";
        return false;
    }
    if (incoming_grades.empty()) {
        error_message = "The import file has no grades.";
        return false;
    }

    vector<Student> students;
    vector<CourseInfo> courses;
    vector<Grade> updated_grades;
    if (!store.loadStudents("data/students.txt", students) ||
        !store.loadCourses(courses) ||
        !store.loadGrades("data/grades.txt", updated_grades)) {
        error_message = "Could not load students, courses or grades.";
        return false;
    }

    for (const Grade& incoming : incoming_grades) {
        bool student_found = false;
        for (const Student& student : students) {
            if (student.student_id == incoming.student_id && student.class_id == class_id) {
                student_found = true;
                break;
            }
        }
        if (!student_found) {
            error_message = "Student not found in this class: " + incoming.student_id;
            return false;
        }

        bool course_found = false;
        for (const CourseInfo& course : courses) {
            if (course.course_id == incoming.course_id) {
                course_found = true;
                break;
            }
        }
        if (!course_found) {
            error_message = "Course ID not found: " + incoming.course_id;
            return false;
        }

        for (const Grade& grade : updated_grades) {
            if (grade.student_id == incoming.student_id && grade.course_id == incoming.course_id) {
                error_message = "Duplicate grade: " + incoming.student_id + " " + incoming.course_id;
                return false;
            }
        }
        updated_grades.push_back(incoming);
    }

    if (!store.saveGrades(updated_grades)) {
        error_message = "Could not save the imported grades.";
        return false;
    }

    imported_count = incoming_grades.size();
    return true;
}

bool TeacherService::getClassFollowUp(const DataStore& store, const string& username,const string& class_id,const string& course_id,vector<FollowUpEntry>& entries,string& error_message) const {
    
    vector<string> class_ids;
    if (!store.loadTeacherClasses(username, class_ids)) {
        error_message = "Could not load teacher class assignments.";
        return false;
    }
    if (find(class_ids.begin(), class_ids.end(), class_id) == class_ids.end()) {
        error_message = "Class not assigned to this teacher.";
        return false;
    }

    vector<CourseInfo> courses;
    if (!store.loadCourses(courses)) {
        error_message = "Could not load courses.";
        return false;
    }
    bool course_found = false;
    for (const CourseInfo& course : courses) {
        if (course.course_id == course_id) {
            course_found = true;
            break;
        }
    }
    if (!course_found) {
        error_message = "Course ID not found.";
        return false;
    }

    vector<Student> students;
    vector<Grade> grades;
    if (!store.loadStudents("data/students.txt", students) ||
        !store.loadGrades("data/grades.txt", grades)) {
        error_message = "Could not load students or grades.";
        return false;
    }

    vector<FollowUpEntry> result;
    for (const Student& student : students) {
        if (student.class_id != class_id) {
            continue;
        }

        FollowUpEntry entry;
        entry.student_id = student.student_id;
        entry.name = student.name;
        for (const Grade& grade : grades) {
            if (grade.student_id == student.student_id && grade.course_id == course_id) {
                if (entry.has_score) {
                    error_message = "Multiple grades found for student " + student.student_id + ".";
                    return false;
                }
                entry.has_score = true;
                entry.score = grade.score;
            }
        }

        if (!entry.has_score || entry.score < 60.0) {
            result.push_back(entry);
        }
    }

    entries = result;
    return true;
}

bool TeacherService::exportClassFollowUp(const string& class_id,const string& course_id,const vector<FollowUpEntry>& entries,string& report_path,string& error_message) const {

    const filesystem::path export_folder = "exports/teacher";
    error_code error;
    filesystem::create_directories(export_folder, error);
    if (error) {
        error_message = "Could not create the export folder.";
        return false;
    }

    int number = 1;
    filesystem::path report_folder = export_folder / "follow_up_1";
    while (!filesystem::create_directory(report_folder, error)) {
        if (error) {
            error_message = "Could not create a follow-up report folder.";
            return false;
        }
        ++number;
        report_folder = export_folder / ("follow_up_" + to_string(number));
    }

    const filesystem::path filename = report_folder / "follow_up.txt";
    ofstream output(filename);
    output << "Class: " << class_id << '\n' << "Course: " << course_id << '\n'
           << "Student ID | Name | Score | Status\n";
    for (const FollowUpEntry& entry : entries) {
        output << entry.student_id << " | " << entry.name << " | ";
        if (entry.has_score) {
            output << entry.score << " | Failed\n";
        } else {
            output << "- | Not recorded\n";
        }
    }
    output.close();
    if (!output) {
        filesystem::remove(filename, error);
        filesystem::remove(report_folder, error);
        error_message = "Could not write the follow-up report.";
        return false;
    }

    report_path = filename.generic_string();
    return true;
}

bool TeacherService::previewGradeImpact(const DataStore& store, const string& username,const string& class_id,const Grade& updated_grade,GradeImpactPreview& preview,string& error_message) const {
    if (!(updated_grade.score >= 0.0 && updated_grade.score <= 100.0)) {
        error_message = "Score must be between 0 and 100.";
        return false;
    }

    vector<string> class_ids;
    if (!store.loadTeacherClasses(username, class_ids)) {
        error_message = "Could not load teacher class assignments.";
        return false;
    }
    if (find(class_ids.begin(), class_ids.end(), class_id) == class_ids.end()) {
        error_message = "Class not assigned to this teacher.";
        return false;
    }

    vector<CourseInfo> courses;
    if (!store.loadCourses(courses)) {
        error_message = "Could not load courses.";
        return false;
    }

    bool course_found = false;
    for (const CourseInfo& course : courses) {
        if (course.course_id == updated_grade.course_id) {
            course_found = true;
            break;
        }
    }
    if (!course_found) {
        error_message = "Course ID not found.";
        return false;
    }

    vector<Student> students;
    vector<Grade> grades;
    if (!store.loadStudents("data/students.txt", students) ||
        !store.loadGrades("data/grades.txt", grades)) {
        error_message = "Could not load students or grades.";
        return false;
    }

    bool student_found = false;
    for (const Student& student : students) {
        if (student.student_id == updated_grade.student_id && student.class_id == class_id) {
            student_found = true;
            break;
        }
    }
    if (!student_found) {
        error_message = "Student not found in this class.";
        return false;
    }

    GradeImpactPreview result;
    vector<Grade> trial_grades = grades;
    bool grade_found = false;
    for (Grade& grade : trial_grades) {
        if (grade.student_id == updated_grade.student_id && grade.course_id == updated_grade.course_id) {
            result.old_score = grade.score;
            grade.score = updated_grade.score;
            grade_found = true;
            break;
        }
    }
    if (!grade_found) {
        error_message = "No grade recorded for this student and course.";
        return false;
    }

    ClassCourseStatistics before_stats;
    ClassCourseStatistics after_stats;
    if (!calculateCourseStatistics(students, grades, class_id, updated_grade.course_id, before_stats, error_message) ||
        !calculateCourseStatistics(students, trial_grades, class_id, updated_grade.course_id, after_stats, error_message)) {
        return false;
    }

    GradeService grade_service;
    vector<RankingEntry> before_ranking = grade_service.getClassRanking(
        students, grades, class_id, RankingMetric::Course, updated_grade.course_id);
    vector<RankingEntry> after_ranking = grade_service.getClassRanking(
        students, trial_grades, class_id, RankingMetric::Course, updated_grade.course_id);

    result.rank_before = grade_service.findStudentRank(before_ranking, updated_grade.student_id);
    result.rank_after = grade_service.findStudentRank(after_ranking, updated_grade.student_id);
    result.graded_count = before_stats.graded_count;
    result.pass_rate_before = before_stats.pass_rate;
    result.pass_rate_after = after_stats.pass_rate;
    preview = result;
    return true;
}

bool TeacherService::applyGradeImpact(const DataStore& store, const string& username,const string& class_id,const Grade& updated_grade,const GradeImpactPreview& preview,string& error_message) const {
    GradeImpactPreview current;
    if (!previewGradeImpact(store, username, class_id, updated_grade, current, error_message)) {
        return false;
    }

    if (preview.old_score != current.old_score ||
        preview.rank_before != current.rank_before || preview.rank_after != current.rank_after ||
        preview.graded_count != current.graded_count ||
        preview.pass_rate_before != current.pass_rate_before ||
        preview.pass_rate_after != current.pass_rate_after) {
        error_message = "Grades changed since the preview. Run the preview again.";
        return false;
    }

    return editStudentGrade(store, username, updated_grade, error_message);
}

bool TeacherService::checkStudentInMyClasses(const DataStore& store, const string& username,const string& student_id,string& error_message) const {

    vector<Student> my_students;
    if (!getMyStudents(store, username, my_students, error_message)) {
        return false;
    }

    for (const Student& student : my_students) {
        if (student.student_id == student_id) {
            return true;
        }
    }

    error_message = "Student not found in your classes.";
    return false;
}
