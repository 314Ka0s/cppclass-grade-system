#include <iostream>
#include <string>
#include <vector>
#include "AuthService.h"
#include "DataStore.h"
#include "StudentService.h"
#include <limits>
#include "AdminService.h"
#include "BackupService.h"
#include "GradeService.h"
#include "TeacherService.h"
#include <sstream>
#include <iomanip>
#include <cmath>

using namespace std;

class RoleMenu {
public:
    virtual void show(const DataStore& store, const string& username) const = 0;

    virtual ~RoleMenu() = default;
};

static void logOperation(const DataStore& store, const string& username, Role role, const string& operation, const string& details) {
    if (!store.appendOperationLog(username, role, operation, details)) {
        cerr << "Could not save operation log." << endl;
    }
}

static bool readCourseCredits(double& credits, bool keep_existing) {
    while (true) {
        cout << (keep_existing ? "New credits (Enter to keep): " :
                                 "Credits (positive number, Enter to cancel): ");
        string line;
        if (!getline(cin, line)) {
            return false;
        }
        if (line.empty()) {
            return keep_existing;
        }

        istringstream input(line);
        double value = 0.0;
        string extra;
        if ((input >> value) && !(input >> extra) && isfinite(value) && value > 0.0) {
            credits = value;
            return true;
        }

        cout << "Enter one positive number, for example 1.5." << endl;
    }
}

class StudentMenu : public RoleMenu {
public:
    StudentMenu(AuthService& auth_service) : auth(auth_service) {
    }//构造函数

    void show(const DataStore& store, const string& username) const override {
        while (true) {
            cout << "\n=== Student menu ===\n";
            cout << "1. Academic records\n";
            cout << "2. Profile and account\n";
            cout << "0. Exit\n";
            cout << "Choice: ";

            int choice;
            if (!(cin >> choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1:
                    showAcademicMenu(store, username);
                    break;

                case 2:
                    showAccountMenu(store, username);
                    break;

                default:
                    cout << "Invalid choice." << endl;
                    break;
            }
        }
    }

private:
    AuthService& auth;

    void showAcademicMenu(const DataStore& store, const string& username) const {
        StudentService service;

        while (true) {
            cout << "\n=== Academic records ===\n";
            cout << "1. View my grades\n";
            cout << "2. View my course progress\n";
            cout << "3. Try a different score\n";
            cout << "4. Export my grades\n";
            cout << "0. Back to student menu\n";
            cout << "Choice: ";

            int choice;
            if (!(cin >> choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: {
                    vector<Student> students;
                    if (!store.loadStudents("data/students.txt", students)) {
                        cout << "Could not load student profiles." << endl;
                        break;
                    }

                    Student profile;
                    if (!service.getMyProfile(students, username, profile)) {
                        cout << "No profile found for this account." << endl;
                        break;
                    }

                    vector<Grade> grades;
                    if (!store.loadGrades("data/grades.txt", grades)) {
                        cout << "Could not load grades." << endl;
                        break;
                    }

                    GradeSummary summary = service.getMyGrades(grades, profile.student_id);
                    logOperation(store, username, Role::Student, "VIEW_GRADES", "student=" + profile.student_id);
                    if (summary.grades.empty()) {
                        cout << "No grades recorded." << endl;
                        break;
                    }

                    for (const Grade& grade : summary.grades) {
                        cout << grade.course_id << ": " << grade.score << '\n';
                    }
                    cout << "Total: " << summary.total << '\n'
                         << "Average: " << summary.average << '\n';

                    vector<CourseInfo> courses;
                    double gpa = 0.0;
                    if (!store.loadCourses(courses)) {
                        cout << "GPA unavailable: could not load courses." << endl;
                    } else if (!service.calculateGpa(summary.grades, courses, gpa)) {
                        cout << "GPA unavailable: course credits are missing." << endl;
                    } else {
                        ostringstream gpa_text;
                        gpa_text << fixed << setprecision(2) << gpa;
                        cout << "GPA: " << gpa_text.str() << '\n';
                    }

                    GradeService grade_service;
                    vector<RankingEntry> total_ranking = grade_service.getClassRanking(
                        students, grades, profile.class_id, RankingMetric::Total);
                    vector<RankingEntry> average_ranking = grade_service.getClassRanking(
                        students, grades, profile.class_id, RankingMetric::Average);

                    cout << "Class rank by total: "
                         << grade_service.findStudentRank(total_ranking, profile.student_id) << '\n';
                    cout << "Class rank by average: "
                         << grade_service.findStudentRank(average_ranking, profile.student_id) << '\n';

                    for (const Grade& grade : summary.grades) {
                        vector<RankingEntry> course_ranking = grade_service.getClassRanking(
                            students, grades, profile.class_id, RankingMetric::Course, grade.course_id);

                        cout << grade.course_id << " class rank: "
                             << grade_service.findStudentRank(course_ranking, profile.student_id) << '\n';
                    }
                    break;
                }

                case 2: {
                    vector<Student> students;
                    if (!store.loadStudents("data/students.txt", students)) {
                        cout << "Could not load student profiles." << endl;
                        break;
                    }

                    Student profile;
                    if (!service.getMyProfile(students, username, profile)) {
                        cout << "No profile found for this account." << endl;
                        break;
                    }

                    vector<CourseInfo> courses;
                    if (!store.loadCourses(courses)) {
                        cout << "Could not load courses." << endl;
                        break;
                    }

                    if (courses.empty()) {
                        cout << "No courses found." << endl;
                        break;
                    }

                    vector<Grade> grades;
                    if (!store.loadGrades("data/grades.txt", grades)) {
                        cout << "Could not load grades." << endl;
                        break;
                    }

                    vector<CourseProgress> progress = service.getMyCourseProgress(
                        courses, grades, profile.student_id);
                    logOperation(store, username, Role::Student, "VIEW_COURSE_PROGRESS",
                                 "student=" + profile.student_id);

                    cout << "Course ID | Course name | Score | Status\n";
                    for (const CourseProgress& item : progress) {
                        cout << item.course_id << " | " << item.course_name << " | ";
                        if (item.status == CourseStatus::NotRecorded) {
                            cout << "- | Not recorded\n";
                        } else if (item.status == CourseStatus::Failed) {
                            cout << item.score << " | Failed\n";
                        } else {
                            cout << item.score << " | Passed\n";
                        }
                    }
                    break;
                }

                case 3: {
                    vector<Student> students;
                    if (!store.loadStudents("data/students.txt", students)) {
                        cout << "Could not load student profiles." << endl;
                        break;
                    }

                    Student profile;
                    if (!service.getMyProfile(students, username, profile)) {
                        cout << "No profile found for this account." << endl;
                        break;
                    }

                    vector<Grade> grades;
                    if (!store.loadGrades("data/grades.txt", grades)) {
                        cout << "Could not load grades." << endl;
                        break;
                    }

                    GradeSummary summary = service.getMyGrades(grades, profile.student_id);
                    if (summary.grades.empty()) {
                        cout << "No grades recorded." << endl;
                        break;
                    }

                    cout << "Recorded courses:\n";
                    for (const Grade& grade : summary.grades) {
                        cout << grade.course_id << ": " << grade.score << '\n';
                    }

                    string course_id;
                    string score_text;
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Course ID: ";
                    if (!getline(cin, course_id)) {
                        return;
                    }

                    cout << "Trial score (0-100): ";
                    if (!getline(cin, score_text)) {
                        return;
                    }

                    istringstream input(score_text);
                    string extra;
                    double new_score = 0.0;
                    if (!(input >> new_score) || (input >> extra)) {
                        cout << "Enter one numeric score." << endl;
                        break;
                    }

                    AverageTrial trial;
                    string error_message;
                    if (!service.simulateAverage(summary, course_id, new_score, trial, error_message)) {
                        cout << error_message << endl;
                        break;
                    }

                    ostringstream report;
                    report << fixed << setprecision(2)
                           << "Total: " << summary.total << " -> " << trial.total << '\n'
                           << "Average: " << summary.average << " -> " << trial.average << '\n';
                    cout << report.str();
                    logOperation(store, username, Role::Student, "SIMULATE_AVERAGE",
                                 "course=" + course_id);
                    break;
                }

                case 4: {
                    vector<Student> students;
                    if (!store.loadStudents("data/students.txt", students)) {
                        cout << "Could not load student profiles." << endl;
                        break;
                    }

                    Student profile;
                    if (!service.getMyProfile(students, username, profile)) {
                        cout << "No profile found for this account." << endl;
                        break;
                    }

                    vector<Grade> grades;
                    if (!store.loadGrades("data/grades.txt", grades)) {
                        cout << "Could not load grades." << endl;
                        break;
                    }

                    string course_id;
                    string report_path;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Course ID (Enter for all courses): ";
                    if (!getline(cin, course_id)) {
                        return;
                    }

                    if (service.exportMyGrades(profile, grades, course_id, report_path, error_message)) {
                        cout << "Report saved to " << report_path << endl;
                        logOperation(store, username, Role::Student, "EXPORT_GRADES",
                                     "course=" + (course_id.empty() ? "all" : course_id));
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                default:
                    cout << "Invalid choice." << endl;
                    break;
            }
        }
    }

    void showAccountMenu(const DataStore& store, const string& username) const {
        StudentService service;

        while (true) {
            cout << "\n=== Profile and account ===\n";
            cout << "1. View my profile\n";
            cout << "2. View my login history\n";
            cout << "3. Change my password\n";
            cout << "0. Back to student menu\n";
            cout << "Choice: ";

            int choice;
            if (!(cin >> choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: {
                    vector<Student> students;
                    if (!store.loadStudents("data/students.txt", students)) {
                        cout << "Could not load student profiles." << endl;
                        break;
                    }

                    Student profile;
                    if (!service.getMyProfile(students, username, profile)) {
                        cout << "No profile found for this account." << endl;
                        break;
                    }

                    logOperation(store, username, Role::Student, "VIEW_PROFILE", "student=" + profile.student_id);
                    cout << "Student ID: " << profile.student_id << '\n'
                         << "Name: " << profile.name << '\n'
                         << "Gender: " << profile.gender << '\n'
                         << "Grade: " << profile.grade << '\n'
                         << "Class: " << profile.class_id << '\n'
                         << "Contact: " << profile.contact << '\n';
                    break;
                }

                case 2: {
                    vector<string> records;
                    if (!store.loadLoginRecords(username, records)) {
                        cout << "Could not read login history." << endl;
                        break;
                    }

                    logOperation(store, username, Role::Student, "VIEW_LOGIN_HISTORY",
                                 "count=" + to_string(records.size()));
                    if (records.empty()) {
                        cout << "No login records." << endl;
                    } else {
                        for (const string& record : records) {
                            cout << record << endl;
                        }
                    }
                    break;
                }

                case 3: {
                    string old_password;
                    string new_password;
                    string error_message;

                    cout << "Old password: ";
                    if (!(cin >> old_password)) {
                        return;
                    }

                    cout << "New password (no spaces): ";
                    if (!(cin >> new_password)) {
                        return;
                    }

                    if (auth.changePassword(username, old_password, new_password,
                                store, error_message)) {
                       cout << "Password changed." << endl;
                       logOperation(store, username, Role::Student, "CHANGE_PASSWORD", "Changed own password");
                       } else {
                       cout << error_message << endl;
                      }

                     break;
                }

                default:
                    cout << "Invalid choice." << endl;
                    break;
            }
        }
    }
};

class TeacherMenu : public RoleMenu {
public:
    TeacherMenu(AuthService& auth_service) : auth(auth_service) {
    }

    void show(const DataStore& store, const string& username) const override {
        while (true) {
            cout << "\n=== Teacher menu ===\n";
            cout << "1. Student management\n";
            cout << "2. Grade management\n";
            cout << "3. Class analysis and reports\n";
            cout << "4. Change my password\n";
            cout << "0. Exit\n";
            cout << "Choice: ";

            int choice;
            if (!(cin >> choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1:
                    showStudentMenu(store, username);
                    break;

                case 2:
                    showGradeMenu(store, username);
                    break;

                case 3:
                    showAnalysisMenu(store, username);
                    break;

                case 4: {
                    string old_password;
                    string new_password;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Old password: ";
                    if (!getline(cin, old_password)) {
                        return;
                    }

                    cout << "New password (no spaces): ";
                    if (!getline(cin, new_password)) {
                        return;
                    }

                    if (auth.changePassword(username, old_password, new_password, store, error_message)) {
                        cout << "Password changed." << endl;
                        logOperation(store, username, Role::Teacher, "CHANGE_PASSWORD",
                                     "Changed own password");
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                default:
                    cout << "Invalid choice." << endl;
                    break;
            }
        }
    }

private:
    AuthService& auth;

    void showStudentMenu(const DataStore& store, const string& username) const {
        TeacherService service;

        while (true) {
            cout << "\n=== Student management ===\n";
            cout << "1. View students in my classes\n";
            cout << "2. Search students\n";
            cout << "3. Edit a student in my classes\n";
            cout << "0. Back to teacher menu\n";
            cout << "Choice: ";

            int choice;
            if (!(cin >> choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: {
                    vector<Student> my_students;
                    string error_message;
                    if (!service.getMyStudents(store, username, my_students, error_message)) {
                        cout << error_message << endl;
                        break;
                    }

                    logOperation(store, username, Role::Teacher, "VIEW_STUDENTS",
                                 "count=" + to_string(my_students.size()));
                    if (my_students.empty()) {
                        cout << "No students found." << endl;
                        break;
                    }

                    cout << "Student ID | Name | Class\n";
                    for (const Student& student : my_students) {
                        cout << student.student_id << " | "
                             << student.name << " | "
                             << student.class_id << '\n';
                    }
                    break;
                }

                case 2: {
                    string keyword;
                    vector<Student> matches;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Name or student ID: ";
                    if (!getline(cin, keyword)) {
                        return;
                    }

                    if (!service.searchMyStudents(store, username, keyword, matches, error_message)) {
                        cout << error_message << endl;
                        break;
                    }

                    logOperation(store, username, Role::Teacher, "SEARCH_STUDENTS",
                                 "matches=" + to_string(matches.size()));
                    if (matches.empty()) {
                        cout << "No matching students in your classes." << endl;
                        break;
                    }

                    cout << "Student ID | Name | Class\n";
                    for (const Student& student : matches) {
                        cout << student.student_id << " | "
                             << student.name << " | "
                             << student.class_id << '\n';
                    }
                    break;
                }

                case 3: {
                    Student changes;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Student ID to edit: ";
                    if (!getline(cin, changes.student_id)) {
                        return;
                    }
                    if (changes.student_id.empty()) {
                        cout << "Enter a student ID." << endl;
                        break;
                    }

                    cout << "Press Enter to keep the current value.\n";

                    cout << "New name: ";
                    if (!getline(cin, changes.name)) {
                        return;
                    }

                    cout << "New gender: ";
                    if (!getline(cin, changes.gender)) {
                        return;
                    }

                    cout << "New year: ";
                    if (!getline(cin, changes.grade)) {
                        return;
                    }

                    cout << "New contact: ";
                    if (!getline(cin, changes.contact)) {
                        return;
                    }

                    if (service.editMyStudent(store, username, changes, error_message)) {
                        cout << "Student updated." << endl;
                        logOperation(store, username, Role::Teacher, "EDIT_STUDENT",
                                     "student=" + changes.student_id);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                default:
                    cout << "Invalid choice." << endl;
                    break;
            }
        }
    }

    void showGradeMenu(const DataStore& store, const string& username) const {
        TeacherService service;

        while (true) {
            cout << "\n=== Grade management ===\n";
            cout << "1. Add a grade for my student\n";
            cout << "2. Edit a grade for my student\n";
            cout << "3. Import class grades from text file\n";
            cout << "4. Preview grade change impact\n";
            cout << "0. Back to teacher menu\n";
            cout << "Choice: ";

            int choice;
            if (!(cin >> choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: {
                    Grade new_grade{};
                    string score_text;
                    string extra;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    cout << "Student ID: ";
                    if (!getline(cin, new_grade.student_id)) {
                        return;
                    }

                    cout << "Course ID: ";
                    if (!getline(cin, new_grade.course_id)) {
                        return;
                    }

                    cout << "Score (0-100): ";
                    if (!getline(cin, score_text)) {
                        return;
                    }

                    istringstream score_input(score_text);
                    if (!(score_input >> new_grade.score) || (score_input >> extra)) {
                        cout << "Enter one numeric score." << endl;
                        break;
                    }

                    if (service.addStudentGrade(store, username, new_grade, error_message)) {
                        cout << "Grade added." << endl;
                        logOperation(store, username, Role::Teacher, "ADD_GRADE",
                                     "student=" + new_grade.student_id + " course=" + new_grade.course_id);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 2: {
                    Grade updated_grade{};
                    string score_text;
                    string extra;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    cout << "Student ID: ";
                    if (!getline(cin, updated_grade.student_id)) {
                        return;
                    }

                    cout << "Course ID: ";
                    if (!getline(cin, updated_grade.course_id)) {
                        return;
                    }

                    cout << "New score (0-100): ";
                    if (!getline(cin, score_text)) {
                        return;
                    }

                    istringstream score_input(score_text);
                    if (!(score_input >> updated_grade.score) || (score_input >> extra)) {
                        cout << "Enter one numeric score." << endl;
                        break;
                    }

                    if (service.editStudentGrade(store, username, updated_grade, error_message)) {
                        cout << "Grade updated." << endl;
                        logOperation(store, username, Role::Teacher, "EDIT_GRADE",
                                     "student=" + updated_grade.student_id + " course=" + updated_grade.course_id);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 3: {
                    string class_id;
                    string filename;
                    string error_message;
                    size_t imported_count = 0;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Class ID: ";
                    if (!getline(cin, class_id)) {
                        return;
                    }

                    cout << "Grade file path: ";
                    if (!getline(cin, filename)) {
                        return;
                    }

                    if (service.importClassGrades(store, username, class_id, filename,
                                                  imported_count, error_message)) {
                        cout << "Grades imported: " << imported_count << endl;
                        string details = "class=" + class_id + " count=" + to_string(imported_count);
                        logOperation(store, username, Role::Teacher, "IMPORT_GRADES", details);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 4: {
                    string class_id;
                    string score_text;
                    string error_message;
                    Grade updated_grade{};

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Class ID: ";
                    if (!getline(cin, class_id)) {
                        return;
                    }
                    cout << "Student ID: ";
                    if (!getline(cin, updated_grade.student_id)) {
                        return;
                    }
                    cout << "Course ID: ";
                    if (!getline(cin, updated_grade.course_id)) {
                        return;
                    }
                    cout << "Trial score (0-100): ";
                    if (!getline(cin, score_text)) {
                        return;
                    }

                    istringstream input(score_text);
                    string extra;
                    if (!(input >> updated_grade.score) || (input >> extra)) {
                        cout << "Enter one numeric score." << endl;
                        break;
                    }

                    GradeImpactPreview preview;
                    if (!service.previewGradeImpact(store, username, class_id, updated_grade, preview, error_message)) {
                        cout << error_message << endl;
                        break;
                    }

                    ostringstream report;
                    report << fixed << setprecision(2)
                           << "Score: " << preview.old_score << " -> " << updated_grade.score << '\n'
                           << "Course rank: " << preview.rank_before << " -> " << preview.rank_after << '\n'
                           << "Class pass rate: " << preview.pass_rate_before << "% -> "
                           << preview.pass_rate_after << "%\n"
                           << "Graded students: " << preview.graded_count << '\n';
                    cout << report.str();

                    string details = "class=" + class_id + " student=" + updated_grade.student_id +
                                     " course=" + updated_grade.course_id;
                    logOperation(store, username, Role::Teacher, "PREVIEW_GRADE_CHANGE", details);

                    cout << "Type yes to save the new grade: ";
                    string confirmation;
                    if (!getline(cin, confirmation)) {
                        return;
                    }
                    if (confirmation != "yes") {
                        cout << "Grade change cancelled." << endl;
                        break;
                    }

                    if (service.applyGradeImpact(store, username, class_id, updated_grade, preview, error_message)) {
                        cout << "Grade updated." << endl;
                        logOperation(store, username, Role::Teacher, "APPLY_PREVIEWED_GRADE", details);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                default:
                    cout << "Invalid choice." << endl;
                    break;
            }
        }
    }

    void showAnalysisMenu(const DataStore& store, const string& username) const {
        TeacherService service;

        while (true) {
            cout << "\n=== Class analysis and reports ===\n";
            cout << "1. View class grade statistics\n";
            cout << "2. View class rankings\n";
            cout << "3. Export class reports\n";
            cout << "4. Export class grade charts\n";
            cout << "5. Class follow-up list\n";
            cout << "0. Back to teacher menu\n";
            cout << "Choice: ";

            int choice;
            if (!(cin >> choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: {
                    string class_id;
                    string course_id;
                    string error_message;
                    ClassCourseStatistics stats;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Class ID: ";
                    if (!getline(cin, class_id)) {
                        return;
                    }

                    cout << "Course ID: ";
                    if (!getline(cin, course_id)) {
                        return;
                    }

                    if (!service.getClassCourseStatistics(store, username, class_id, course_id,
                                                          stats, error_message)) {
                        cout << error_message << endl;
                        break;
                    }
                    logOperation(store, username, Role::Teacher, "VIEW_STATISTICS",
                                 "class=" + class_id + " course=" + course_id);
                    if (stats.graded_count == 0) {
                        cout << "No grades recorded for this class and course." << endl;
                        break;
                    }

                    ostringstream report;
                    report << fixed << setprecision(2)
                           << "Graded students: " << stats.graded_count << '\n'
                           << "Average: " << stats.average << '\n'
                           << "Highest: " << stats.highest << '\n'
                           << "Lowest: " << stats.lowest << '\n'
                           << "Passed: " << stats.pass_count << '\n'
                           << "Failed: " << stats.fail_count << '\n'
                           << "Pass rate: " << stats.pass_rate << "%\n";
                    cout << report.str();
                    break;
                }

                case 2: {
                    string class_id;
                    string metric_choice;
                    string course_id;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Class ID: ";
                    if (!getline(cin, class_id)) {
                        return;
                    }

                    cout << "1. Total  2. Average  3. Single course\n";
                    cout << "Ranking type: ";
                    if (!getline(cin, metric_choice)) {
                        return;
                    }

                    RankingMetric metric = RankingMetric::Total;
                    if (metric_choice == "2") {
                        metric = RankingMetric::Average;
                    } else if (metric_choice == "3") {
                        metric = RankingMetric::Course;
                        cout << "Course ID: ";
                        if (!getline(cin, course_id)) {
                            return;
                        }
                    } else if (metric_choice != "1") {
                        cout << "Invalid ranking type." << endl;
                        break;
                    }

                    bool ascending = false;
                    while (true) {
                        vector<RankingEntry> ranking;
                        if (!service.getMyClassRanking(store, username, class_id, metric,
                                                       course_id, ascending, ranking, error_message)) {
                            cout << error_message << endl;
                            break;
                        }

                        logOperation(store, username, Role::Teacher, "VIEW_RANKING",
                                     "class=" + class_id + " type=" + metric_choice + " course=" + course_id);
                        if (ranking.empty()) {
                            cout << "No grades to rank." << endl;
                        } else {
                            ostringstream table;
                            table << (ascending ? "Score order: low to high\n" :
                                                  "Score order: high to low\n")
                                  << "Rank | Student ID | Score\n"
                                  << fixed << setprecision(2);
                            for (const RankingEntry& entry : ranking) {
                                table << entry.rank << " | " << entry.student_id
                                      << " | " << entry.score << '\n';
                            }
                            cout << table.str();
                        }

                        string action;
                        cout << "1. Refresh  2. Reverse score order  0. Back\n";
                        cout << "Choice: ";
                        if (!getline(cin, action)) {
                            return;
                        }
                        if (action == "0") {
                            break;
                        }
                        if (action == "2") {
                            ascending = !ascending;
                        } else if (action != "1") {
                            cout << "Invalid choice." << endl;
                        }
                    }
                    break;
                }

                case 3: {
                    string class_id;
                    string report_path;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Class ID: ";
                    if (!getline(cin, class_id)) {
                        return;
                    }

                    if (service.exportClassReports(store, username, class_id, report_path, error_message)) {
                        cout << "Reports saved to " << report_path << endl;
                        logOperation(store, username, Role::Teacher, "EXPORT_CLASS_REPORTS",
                                     "class=" + class_id);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 4: {
                    string class_id;
                    string course_id;
                    string chart_path;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Class ID: ";
                    if (!getline(cin, class_id)) {
                        return;
                    }

                    cout << "Course ID: ";
                    if (!getline(cin, course_id)) {
                        return;
                    }

                    if (service.exportClassCharts(store, username, class_id, course_id, chart_path, error_message)) {
                        cout << "Charts saved to " << chart_path << endl;
                        logOperation(store, username, Role::Teacher, "EXPORT_CLASS_CHARTS",
                                     "class=" + class_id + " course=" + course_id);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 5: {
                    string class_id;
                    string course_id;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Class ID: ";
                    if (!getline(cin, class_id)) {
                        return;
                    }

                    cout << "Course ID: ";
                    if (!getline(cin, course_id)) {
                        return;
                    }

                    vector<FollowUpEntry> entries;
                    if (!service.getClassFollowUp(store, username, class_id, course_id, entries, error_message)) {
                        cout << error_message << endl;
                        break;
                    }
                    string details = "class=" + class_id + " course=" + course_id;
                    logOperation(store, username, Role::Teacher, "VIEW_CLASS_FOLLOW_UP", details);

                    if (entries.empty()) {
                        cout << "No students need follow-up." << endl;
                        break;
                    }

                    cout << "Student ID | Name | Score | Status\n";
                    for (const FollowUpEntry& entry : entries) {
                        cout << entry.student_id << " | " << entry.name << " | ";
                        if (entry.has_score) {
                            cout << entry.score << " | Failed\n";
                        } else {
                            cout << "- | Not recorded\n";
                        }
                    }

                    cout << "Type yes to export this list: ";
                    string choice;
                    if (!getline(cin, choice)) {
                        return;
                    }
                    if (choice == "yes") {
                        string report_path;
                        if (service.exportClassFollowUp(class_id, course_id, entries, report_path, error_message)) {
                            cout << "Report saved to " << report_path << endl;
                            logOperation(store, username, Role::Teacher, "EXPORT_CLASS_FOLLOW_UP", details);
                        } else {
                            cout << error_message << endl;
                        }
                    }
                    break;
                }

                default:
                    cout << "Invalid choice." << endl;
                    break;
            }
        }
    }
};

class AdminMenu : public RoleMenu {
public:
    void show(const DataStore& store, const string& actor) const override {
        while (cin) {
            cout << "\n=== Admin menu ===\n";
            cout << "1. Student management\n";
            cout << "2. Class management\n";
            cout << "3. Course management\n";
            cout << "4. Grade management\n";
            cout << "5. Account management\n";
            cout << "6. Operation logs\n";
            cout << "7. Backup and restore\n";
            cout << "0. Exit\n";
            cout << "Choice: ";

            int choice;
            if (!(cin >> choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: 
                    showStudentMenu(store, actor);
                    break;
                

                case 2:
                    showClassMenu(store, actor);
                    break;

                case 3:
                    showCourseMenu(store, actor);
                    break;

                case 4:
                    showGradeMenu(store, actor);
                    break;

                case 5:
                    showAccountMenu(store, actor);
                    break;

                case 6:
                    showOperationLogMenu(store, actor);
                    break;

                case 7:
                    if (showBackupMenu(store, actor)) {
                        return;
                    }
                    break;

                default:
                    cout << "Invalid choice." << endl;
                    break;
            }
        }
    }

private:
    bool showBackupMenu(const DataStore& store, const string& actor) const {
        BackupService service;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        while (true) {
            cout << "\n=== Backup and restore ===\n"
                 << "1. Create backup\n"
                 << "2. Restore a backup\n"
                 << "0. Back to admin menu\n"
                 << "Choice: ";

            string choice;
            if (!getline(cin, choice) || choice == "0") {
                return false;
            }

            string error_message;
            if (choice == "1") {
                string backup_path;
                if (service.createBackup(store, actor, backup_path, error_message)) {
                    cout << "Backup saved to " << backup_path << endl;
                    logOperation(store, actor, Role::Admin, "CREATE_BACKUP", backup_path);
                } else {
                    cout << error_message << endl;
                }
            } else if (choice == "2") {
                string number;
                cout << "Backup number (e.g. 1 for backups/backup_1): ";
                if (!getline(cin, number)) {
                    return false;
                }

                string confirmation;
                cout << "Restoring will replace current system data. Type yes to continue: ";
                if (!getline(cin, confirmation)) {
                    return false;
                }
                if (confirmation != "yes") {
                    cout << "Restore cancelled." << endl;
                    continue;
                }

                string safety_backup;
                if (service.restoreBackup(store, actor, number, safety_backup, error_message)) {
                    cout << "Data restored. Safety backup: " << safety_backup << endl;
                    logOperation(store, actor, Role::Admin, "RESTORE_BACKUP", "backup_" + number);
                    cout << "Please restart the program and sign in again." << endl;
                    return true;
                }
                cout << error_message << endl;
            } else {
                cout << "Invalid choice." << endl;
            }
        }
    }

    void showOperationLogMenu(const DataStore& store, const string& actor) const {
        AdminService service;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        while (true) {
            cout << "\n=== Operation logs ===\n"
                 << "1. Search logs\n"
                 << "2. Export logs\n"
                 << "3. Clear logs\n"
                 << "0. Back to admin menu\n"
                 << "Choice: ";

            string choice;
            if (!getline(cin, choice) || choice == "0") {
                return;
            }

            string error_message;
            if (choice == "3") {
                cout << "Type yes to clear operation logs: ";
                string confirmation;
                if (!getline(cin, confirmation)) {
                    return;
                }
                if (confirmation != "yes") {
                    cout << "Clear cancelled." << endl;
                } else if (service.clearOperationLogs(store, actor, error_message)) {
                    cout << "Operation logs cleared. The clear action was recorded." << endl;
                } else {
                    cout << error_message << endl;
                }
                continue;
            }

            if (choice != "1" && choice != "2") {
                cout << "Invalid choice." << endl;
                continue;
            }

            cout << "Keyword (Enter for all): ";
            string keyword;
            if (!getline(cin, keyword)) {
                return;
            }

            string operation;
            if (choice == "1") {
                vector<string> records;
                if (!service.searchOperationLogs(store, actor, keyword, records, error_message)) {
                    cout << error_message << endl;
                    continue;
                }

                if (records.empty()) {
                    cout << "No matching operation logs." << endl;
                } else {
                    cout << "Time\tUsername\tRole\tOperation\tDetails\n";
                    for (const string& record : records) {
                        cout << record << '\n';
                    }
                }
                operation = "SEARCH_OPERATION_LOGS";
            } else {
                string report_path;
                if (!service.exportOperationLogs(store, actor, keyword, report_path, error_message)) {
                    cout << error_message << endl;
                    continue;
                }
                cout << "Logs saved to " << report_path << endl;
                operation = "EXPORT_OPERATION_LOGS";
            }

            logOperation(store, actor, Role::Admin, operation, "Operation log access");
        }
    }



    void showStudentMenu(const DataStore& store, const string& actor) const {
       while (true) {

        cout << "\n=== Student management ===\n";
        cout << "1. View all students\n";
        cout << "2. Add a student\n";
        cout << "3. Edit a student\n";
        cout << "4. Delete a student\n";
        cout << "0. Back to admin menu\n";
        cout << "Choice: ";

        int choice;
        if (!(cin >> choice)) {
            return;
        }

        switch (choice) {
            case 0:
                return;

            case 1: {
                vector<Student> students;
                if (!store.loadStudents("data/students.txt", students)) {
                    cout << "Could not load student profiles." << endl;
                    break;
                }

                logOperation(store, actor, Role::Admin, "VIEW_STUDENTS",
                             "count=" + to_string(students.size()));
                if (students.empty()) {
                    cout << "No students found." << endl;
                    break;
                }

                cout << "Student ID | Name | Class\n";
                for (const Student& student : students) {
                    cout << student.student_id << " | "
                         << student.name << " | "
                         << student.class_id << '\n';
                }
                break;
            }

            case 2: {
                Student new_student;
                string error_message;

                cin.ignore(numeric_limits<streamsize>::max(), '\n');

                cout << "Enter each field without spaces.\n";
                cout << "Existing student username: ";
                if (!getline(cin, new_student.username)) {
                    return;
                }

                cout << "Student ID: ";
                if (!getline(cin, new_student.student_id)) {
                    return;
                }

                cout << "Name: ";
                if (!getline(cin, new_student.name)) {
                    return;
                }

                cout << "Gender: ";
                if (!getline(cin, new_student.gender)) {
                    return;
                }

                cout << "Year: ";
                if (!getline(cin, new_student.grade)) {
                    return;
                }

                cout << "Class ID: ";
                if (!getline(cin, new_student.class_id)) {
                    return;
                }

                cout << "Contact: ";
                if (!getline(cin, new_student.contact)) {
                    return;
                }

                AdminService service;
                if (service.addStudent(store, new_student, error_message)) {
                    cout << "Student added." << endl;
                    logOperation(store, actor, Role::Admin, "ADD_STUDENT",
                                 "student=" + new_student.student_id);
                } else {
                    cout << error_message << endl;
                }
                break;
            }

            case 3: {
                Student changes;
                string error_message;

                cin.ignore(numeric_limits<streamsize>::max(), '\n');

                cout << "Student ID to edit: ";
                if (!getline(cin, changes.student_id)) {
                return;

                }
                if (changes.student_id.empty()) {
                cout << "Enter a student ID." << endl;
                break;
                }

                cout << "Press Enter to keep the current value.\n";

                cout << "New name: ";
                if (!getline(cin, changes.name)) {
                return;
                }

                cout << "New gender: ";
                if (!getline(cin, changes.gender)) {
                return;
                }

                cout << "New year: ";
                if (!getline(cin, changes.grade)) {
                return;
                }

                cout << "New class ID: ";
                if (!getline(cin, changes.class_id)) {
                return;
                }

                cout << "New contact: ";
                if (!getline(cin, changes.contact)) {
                return;
                }

                AdminService service;
                if (service.editStudent(store, changes, error_message)) {
                cout << "Student updated." << endl;
                logOperation(store, actor, Role::Admin, "EDIT_STUDENT", "student=" + changes.student_id);
                } else {
                cout << error_message << endl;
                }
                break;
            }

            case 4: {
                string student_id;
                string confirmation;
                string error_message;

                cin.ignore(numeric_limits<streamsize>::max(), '\n');

                cout << "Student ID to delete: ";
                if (!getline(cin, student_id)) {
                    return;
                }

                cout << "Delete " << student_id << "? Type yes to confirm: ";
                if (!getline(cin, confirmation)) {
                    return;
                }

                if (confirmation != "yes") {
                    cout << "Deletion cancelled." << endl;
                    break;
                }

                AdminService service;
                if (service.deleteStudent(store, student_id, error_message)) {
                    cout << "Student deleted." << endl;
                    logOperation(store, actor, Role::Admin, "DELETE_STUDENT", "student=" + student_id);
                } else {
                    cout << error_message << endl;
                }
                break;
            }

            default:
                cout << "Invalid choice." << endl;
                break;
        }
    }
}

    void showClassMenu(const DataStore& store, const string& actor) const {
        while (true) {
            cout << "\n=== Class management ===\n";
            cout << "1. View all classes\n";
            cout << "2. Add a class\n";
            cout << "3. Rename a class\n";
            cout << "4. Delete a class\n";
            cout << "0. Back to admin menu\n";
            cout << "Choice: ";

            int choice;
            if (!(cin >> choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: {
                    vector<ClassInfo> classes;
                    if (!store.loadClasses(classes)) {
                        cout << "Could not load classes." << endl;
                        break;
                    }

                    logOperation(store, actor, Role::Admin, "VIEW_CLASSES",
                                 "count=" + to_string(classes.size()));
                    if (classes.empty()) {
                        cout << "No classes found." << endl;
                        break;
                    }

                    cout << "Class ID | Name\n";
                    for (const ClassInfo& class_info : classes) {
                        cout << class_info.class_id << " | " << class_info.class_name << '\n';
                    }
                    break;
                }

                case 2: {
                    ClassInfo new_class;
                    string error_message;
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    cout << "Class ID: ";
                    if (!getline(cin, new_class.class_id)) {
                        return;
                    }

                    cout << "Class name (no spaces): ";
                    if (!getline(cin, new_class.class_name)) {
                        return;
                    }

                    AdminService service;
                    if (service.addClass(store, new_class, error_message)) {
                        cout << "Class added." << endl;
                        logOperation(store, actor, Role::Admin, "ADD_CLASS", "class=" + new_class.class_id);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }
                case 3: {
                    string class_id;
                    string new_name;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');//把之前输入知道换行符的内容弃掉

                    cout << "Class ID: ";
                    if (!getline(cin, class_id)) {
                        return;
                    }

                    cout << "New class name (no spaces): ";
                    if (!getline(cin, new_name)) {
                        return;
                    }

                    AdminService service;
                    if (service.renameClass(store, class_id, new_name, error_message)) {
                        cout << "Class renamed." << endl;
                        logOperation(store, actor, Role::Admin, "RENAME_CLASS", "class=" + class_id);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 4: {
                    string class_id;
                    string confirmation;
                    string error_message;   

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    cout << "Class ID: ";
                    if (!getline(cin, class_id)) {
                        return;
                    }

                    cout << "Delete " << class_id << "? Type yes to confirm: ";
                    if (!getline(cin, confirmation)) {
                        return;
                    }

                    if (confirmation != "yes") {
                        cout << "Deletion cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.deleteClass(store, class_id, error_message)) {
                        cout << "Class deleted." << endl;
                        logOperation(store, actor, Role::Admin, "DELETE_CLASS", "class=" + class_id);
                    } else {
                        cout << error_message << endl;
                    }
                        break;
                }

                default:
                    cout << "Invalid choice." << endl;
                    break;
            }
        }
    }

    void showCourseMenu(const DataStore& store, const string& actor) const {
        while (true) {
            cout << "\n=== Course management ===\n";
            cout << "1. View all courses\n";
            cout << "2. Add a course\n";
            cout << "3. Edit a course\n";
            cout << "4. Delete a course\n";
            cout << "0. Back to admin menu\n";
            cout << "Choice: ";

            int choice;
            if (!(cin >> choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: {
                    vector<CourseInfo> courses;
                     if (!store.loadCourses(courses)) {
                        cout << "Could not load courses." << endl;
                        break;
                    }

                    logOperation(store, actor, Role::Admin, "VIEW_COURSES",
                                 "count=" + to_string(courses.size()));
                    if (courses.empty()) {
                        cout << "No courses found." << endl;
                        break;
                    }

                    cout << "Course ID | Name | Credits\n";
                    for (const CourseInfo& course : courses) {
                        cout << course.course_id << " | " << course.course_name << " | ";
                        if (course.credits > 0.0) {
                            cout << course.credits << '\n';
                        } else {
                            cout << "Not set\n";
                        }
                    }
                        break;
                }

                case 2: {
                    CourseInfo new_course;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    cout << "Course ID: ";
                     if (!getline(cin, new_course.course_id)) {
                        return;
                    }

                    cout << "Course name (no spaces): ";
                     if (!getline(cin, new_course.course_name)) {
                        return;
                    }

                    if (!readCourseCredits(new_course.credits, false)) {
                        cout << "Course creation cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.addCourse(store, new_course, error_message)) {
                        cout << "Course added." << endl;
                        logOperation(store, actor, Role::Admin, "ADD_COURSE",
                                     "course=" + new_course.course_id);
                    } else {
                        cout << error_message << endl;
                    }
                        break;
                }

                case 3: {
                    CourseInfo changes;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Course ID: ";
                    if (!getline(cin, changes.course_id)) {
                        return;
                    }

                    cout << "New course name (Enter to keep): ";
                    if (!getline(cin, changes.course_name)) {
                        return;
                    }

                    if (!readCourseCredits(changes.credits, true)) {
                        return;
                    }

                    AdminService service;
                    if (service.editCourse(store, changes, error_message)) {
                        cout << "Course updated." << endl;
                        logOperation(store, actor, Role::Admin, "EDIT_COURSE",
                                     "course=" + changes.course_id);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 4: {
                    string course_id;
                    string confirmation;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    cout << "Course ID: ";
                    if (!getline(cin, course_id)) {
                        return;
                    }

                    cout << "Type yes to delete: ";
                    if (!getline(cin, confirmation)) {
                        return;
                    }

                    if (confirmation != "yes") {
                        cout << "Deletion cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.deleteCourse(store, course_id, error_message)) {
                        cout << "Course deleted." << endl;
                        logOperation(store, actor, Role::Admin, "DELETE_COURSE", "course=" + course_id);
                    } else {
                        cout << error_message << endl;
                    }
                        break;
                }

                default:
                    cout << "Invalid choice." << endl;
                    break;
            }
        }
    }

    void showGradeMenu(const DataStore& store, const string& actor) const {
        while (true) {
            cout << "\n=== Grade management ===\n";
            cout << "1. View all grades\n";
            cout << "2. Add a grade\n";
            cout << "3. Edit a grade\n";
            cout << "4. Delete a grade\n";
            cout << "0. Back to admin menu\n";
            cout << "Choice: ";

            int choice;
            if (!(cin >> choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: {
                    vector<Grade> grades;
                    if (!store.loadGrades("data/grades.txt", grades)) {
                        cout << "Could not load grades." << endl;
                        break;
                    }

                    logOperation(store, actor, Role::Admin, "VIEW_GRADES",
                                 "count=" + to_string(grades.size()));
                    if (grades.empty()) {
                        cout << "No grades recorded." << endl;
                        break;
                    }

                    cout << "Student ID | Course ID | Score\n";
                    for (const Grade& grade : grades) {
                        cout << grade.student_id << " | "
                             << grade.course_id << " | "
                             << grade.score << '\n';
                    }
                    break;
                }

                case 2: {
                    Grade new_grade{};
                    string score_text;
                    string extra;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    cout << "Student ID: ";
                    if (!getline(cin, new_grade.student_id)) {
                        return;
                    }

                    cout << "Course ID: ";
                    if (!getline(cin, new_grade.course_id)) {
                        return;
                    }

                    cout << "Score (0-100): ";
                    if (!getline(cin, score_text)) {
                        return;
                    }

                    istringstream score_input(score_text);
                    if (!(score_input >> new_grade.score) || (score_input >> extra)) {
                        cout << "Enter one numeric score." << endl;
                        break;
                    }

                    GradeService service;
                    if (service.addGrade(store, new_grade, error_message)) {
                        cout << "Grade added." << endl;
                        logOperation(store, actor, Role::Admin, "ADD_GRADE",
                                     "student=" + new_grade.student_id + " course=" + new_grade.course_id);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 3: {
                    Grade updated_grade{};
                    string score_text;
                    string extra;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    cout << "Student ID: ";
                    if (!getline(cin, updated_grade.student_id)) {
                        return;
                    }

                    cout << "Course ID: ";
                    if (!getline(cin, updated_grade.course_id)) {
                        return;
                    }

                    cout << "New score (0-100): ";
                    if (!getline(cin, score_text)) {
                        return;
                    }

                    istringstream score_input(score_text);
                    if (!(score_input >> updated_grade.score) || (score_input >> extra)) {
                        cout << "Enter one numeric score." << endl;
                        break;
                    }

                    GradeService service;
                    if (service.editGrade(store, updated_grade, error_message)) {
                        cout << "Grade updated." << endl;
                        logOperation(store, actor, Role::Admin, "EDIT_GRADE",
                                     "student=" + updated_grade.student_id + " course=" + updated_grade.course_id);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 4: {
                    string student_id;
                    string course_id;
                    string confirmation;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    cout << "Student ID: ";
                    if (!getline(cin, student_id)) {
                        return;
                    }

                    cout << "Course ID: ";
                    if (!getline(cin, course_id)) {
                        return;
                    }

                    cout << "Delete grade for " << student_id << " in "
                         << course_id << "? Type yes to confirm: ";
                    if (!getline(cin, confirmation)) {
                        return;
                    }

                    if (confirmation != "yes") {
                        cout << "Deletion cancelled." << endl;
                        break;
                    }

                    GradeService service;
                    if (service.deleteGrade(store, student_id, course_id, error_message)) {
                        cout << "Grade deleted." << endl;
                        logOperation(store, actor, Role::Admin, "DELETE_GRADE",
                                     "student=" + student_id + " course=" + course_id);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                default:
                    cout << "Invalid choice." << endl;
                    break;
            }
        }
    }

    void showAccountMenu(const DataStore& store, const string& actor) const {
        while (true) {
            cout << "\n=== Account management ===\n";
            cout << "1. Disable an account\n";
            cout << "2. Reset a password\n";
            cout << "3. Add accounts from file\n";
            cout << "4. Delete accounts from file\n";
            cout << "5. Disable accounts from file\n";
            cout << "6. Add an account\n";
            cout << "7. Delete an account\n";
            cout << "0. Back to admin menu\n";
            cout << "Choice: ";

            int choice;
            if (!(cin >> choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: {
                    string username;
                    string confirmation;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Username to disable: ";
                    if (!getline(cin, username)) {
                        return;
                    }
                    if (username.empty()) {
                        cout << "Enter a username." << endl;
                        break;
                    }

                    cout << "Disable " << username << "? Type yes to confirm: ";
                    if (!getline(cin, confirmation)) {
                        return;
                    }
                    if (confirmation != "yes") {
                        cout << "Disable cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.disableAccount(store, username, error_message)) {
                        cout << "Account disabled." << endl;
                        logOperation(store, actor, Role::Admin, "DISABLE_ACCOUNT", "target=" + username);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 2: {
                    string username;
                    string new_password;
                    string confirmation;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Username to reset: ";
                    if (!getline(cin, username)) {
                        return;
                    }
                    if (username.empty()) {
                        cout << "Enter a username." << endl;
                        break;
                    }

                    cout << "New password (no spaces): ";
                    if (!getline(cin, new_password)) {
                        return;
                    }
                    cout << "Reset password for " << username << "? Type yes to confirm: ";
                    if (!getline(cin, confirmation)) {
                        return;
                    }
                    if (confirmation != "yes") {
                        cout << "Password reset cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.resetPassword(store, username, new_password, error_message)) {
                        cout << "Password reset." << endl;
                        logOperation(store, actor, Role::Admin, "RESET_PASSWORD", "target=" + username);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 3: {
                    string filename;
                    string confirmation;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Account list file: ";
                    if (!getline(cin, filename)) {
                        return;
                    }
                    if (filename.empty()) {
                        cout << "Enter a file path." << endl;
                        break;
                    }

                    cout << "Import accounts from " << filename << "? Type yes to confirm: ";
                    if (!getline(cin, confirmation)) {
                        return;
                    }
                    if (confirmation != "yes") {
                        cout << "Account import cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.addAccountsFromFile(store, filename, error_message)) {
                        cout << "Accounts added." << endl;
                        logOperation(store, actor, Role::Admin, "IMPORT_ACCOUNTS", "Account list processed");
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 4: {
                    string filename;
                    string confirmation;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Username list file: ";
                    if (!getline(cin, filename)) {
                        return;
                    }
                    if (filename.empty()) {
                        cout << "Enter a file path." << endl;
                        break;
                    }

                    cout << "Delete accounts listed in " << filename << "? Type yes to confirm: ";
                    if (!getline(cin, confirmation)) {
                        return;
                    }
                    if (confirmation != "yes") {
                        cout << "Account deletion cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.deleteAccountsFromFile(store, filename, error_message)) {
                        cout << "Accounts deleted." << endl;
                        logOperation(store, actor, Role::Admin, "DELETE_ACCOUNTS", "Account list processed");
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 5: {
                    string filename;
                    string confirmation;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Username list file: ";
                    if (!getline(cin, filename)) {
                        return;
                    }
                    if (filename.empty()) {
                        cout << "Enter a file path." << endl;
                        break;
                    }

                    cout << "Disable accounts listed in " << filename << "? Type yes to confirm: ";
                    if (!getline(cin, confirmation)) {
                        return;
                    }
                    if (confirmation != "yes") {
                        cout << "Account disabling cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.disableAccountsFromFile(store, filename, error_message)) {
                        cout << "Accounts disabled." << endl;
                        logOperation(store, actor, Role::Admin, "DISABLE_ACCOUNTS", "Account list processed");
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 6: {
                    Account account{};
                    string role_choice;
                    string confirmation;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Username: ";
                    if (!getline(cin, account.username)) {
                        return;
                    }
                    cout << "Initial password (no spaces): ";
                    if (!getline(cin, account.password)) {
                        return;
                    }
                    cout << "Role (1. Student  2. Teacher): ";
                    if (!getline(cin, role_choice)) {
                        return;
                    }

                    if (role_choice == "1") {
                        account.role = Role::Student;
                    } else if (role_choice == "2") {
                        account.role = Role::Teacher;
                    } else {
                        cout << "Invalid role choice." << endl;
                        break;
                    }

                    cout << "Add account " << account.username << "? Type yes to confirm: ";
                    if (!getline(cin, confirmation)) {
                        return;
                    }
                    if (confirmation != "yes") {
                        cout << "Account creation cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.addAccount(store, account, error_message)) {
                        cout << "Account added." << endl;
                        logOperation(store, actor, Role::Admin, "ADD_ACCOUNT", "target=" + account.username);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 7: {
                    string username;
                    string confirmation;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Username to delete: ";
                    if (!getline(cin, username)) {
                        return;
                    }
                    if (username.empty()) {
                        cout << "Enter a username." << endl;
                        break;
                    }

                    cout << "Delete " << username << "? Type yes to confirm: ";
                    if (!getline(cin, confirmation)) {
                        return;
                    }
                    if (confirmation != "yes") {
                        cout << "Account deletion cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.deleteAccount(store, username, error_message)) {
                        cout << "Account deleted." << endl;
                        logOperation(store, actor, Role::Admin, "DELETE_ACCOUNT", "target=" + username);
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                default:
                    cout << "Invalid choice." << endl;
                    break;
            }
        }
    }
};

void runRoleMenu(const RoleMenu& menu, const DataStore& store,
                 const string& username) {
    menu.show(store, username);
}

int main() {
    DataStore store;
    vector<Account> accounts;

    if (!store.loadAccounts("data/accounts.txt", accounts)) {
        cerr << "Could not load data/accounts.txt." << endl;
        return 1;
    }

    AuthService auth(accounts);

    string username;
    string password;
 
    cout << "Username: ";
    if (!(cin >> username)) {
        return 0;
    }

    cout << "Password: ";
    if (!(cin >> password)) {
        return 0;
    }

    Role role = Role::Student;
    if (!auth.login(username, password, role)) {
        cout << "Login failed." << endl;
        return 0;
    }
    if (!store.appendLoginRecord(username)) {
        cerr << "Could not save login record." << endl;
    }
    logOperation(store, username, role, "LOGIN", "Signed in");

    switch (role) {
        case Role::Student: {
           StudentMenu menu(auth);
            runRoleMenu(menu, store, username);
            break;
        }

        case Role::Teacher: {
            TeacherMenu menu(auth);
            runRoleMenu(menu, store, username);
            break;
        }

        case Role::Admin: {
            AdminMenu menu;
            runRoleMenu(menu, store, username);
            break;
        }
    }

    return 0;
}
