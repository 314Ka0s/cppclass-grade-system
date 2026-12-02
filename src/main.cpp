#include <iostream>
#include <string>
#include <vector>
#include "AuthService.h"
#include "DataStore.h"
#include "StudentService.h"
#include <limits>
#include "AdminService.h"
#include "GradeService.h"
#include "TeacherService.h"
#include <sstream>
#include <iomanip>

using namespace std;

class RoleMenu {
public:
    virtual void show(const DataStore& store, const string& username) const = 0;

    virtual ~RoleMenu() = default;
};

class StudentMenu : public RoleMenu {
public:
    StudentMenu(AuthService& auth_service) : auth(auth_service) {
    }//构造函数

    void show(const DataStore& store, const string& username) const;

private:
    AuthService& auth;
};

void StudentMenu::show(const DataStore& store, const string& username) const {
    StudentService service;

    while (true) {
        cout << "\n=== Student menu ===\n";
        cout << "1. View my login history\n";
        cout << "2. View my profile\n";
        cout << "3. View my grades\n";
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

            case 1: {
                vector<string> records;
                if (!store.loadLoginRecords(username, records)) {
                    cout << "Could not read login history." << endl;
                } else if (records.empty()) {
                    cout << "No login records." << endl;
                } else {
                    for (const string& record : records) {
                        cout << record << endl;
                    }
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

                cout << "Student ID: " << profile.student_id << '\n'
                     << "Name: " << profile.name << '\n'
                     << "Gender: " << profile.gender << '\n'
                     << "Grade: " << profile.grade << '\n'
                     << "Class: " << profile.class_id << '\n'
                     << "Contact: " << profile.contact << '\n';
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

                for (const Grade& grade : summary.grades) {
                    cout << grade.course_id << ": " << grade.score << '\n';
                }
                cout << "Total: " << summary.total << '\n'
                     << "Average: " << summary.average << '\n';
                break;
            }

            case 4: {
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

class TeacherMenu : public RoleMenu {
public:
    TeacherMenu(AuthService& auth_service) : auth(auth_service) {
    }

    void show(const DataStore& store, const string& username) const override {
        TeacherService service;

        while (true) {
            cout << "\n=== Teacher menu ===\n";
            cout << "1. View students in my classes\n";
            cout << "2. Search students\n";
            cout << "3. Edit a student in my classes\n";
            cout << "4. Change my password\n";
            cout << "5. Add a grade for my student\n";
            cout << "6. Edit a grade for my student\n";
            cout << "7. View class grade statistics\n";
            cout << "0. Exit\n";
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
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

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
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 5: {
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
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 6: {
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
                    } else {
                        cout << error_message << endl;
                    }
                    break;
                }

                case 7: {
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

                default:
                    cout << "Invalid choice." << endl;
                    break;
            }
        }
    }

private:
    AuthService& auth;
};

class AdminMenu : public RoleMenu {
public:
    void show(const DataStore& store, const string&) const override {
        while (cin) {
            cout << "\n=== Admin menu ===\n";
            cout << "1. Student management\n";
            cout << "2. Class management\n";
            cout << "3. Course management\n";
            cout << "4. Grade management\n";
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
                    showStudentMenu(store);
                    break;
                

                case 2:
                    showClassMenu(store);
                    break;

                case 3:
                    showCourseMenu(store);
                    break;

                case 4:
                    showGradeMenu(store);
                    break;

                default:
                    cout << "Invalid choice." << endl;
                    break;
            }
        }
    }

private:


    void showStudentMenu(const DataStore& store) const {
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

    void showClassMenu(const DataStore& store) const {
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

    void showCourseMenu(const DataStore& store) const {
        while (true) {
            cout << "\n=== Course management ===\n";
            cout << "1. View all courses\n";
            cout << "2. Add a course\n";
            cout << "3. Rename a course\n";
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

                    if (courses.empty()) {
                        cout << "No courses found." << endl;
                        break;
                    }

                    cout << "Course ID | Name\n";
                    for (const CourseInfo& course : courses) {
                    cout << course.course_id << " | " << course.course_name << '\n';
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

                    AdminService service;
                    if (service.addCourse(store, new_course, error_message)) {
                        cout << "Course added." << endl;
                    } else {
                        cout << error_message << endl;
                    }
                        break;
                }

                case 3: {
                    string course_id;
                    string new_name;
                    string error_message;

                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    cout << "Course ID: ";
                    if (!getline(cin, course_id)) {
                       return;
                    }

                    cout << "New course name (no spaces): ";
                    if (!getline(cin, new_name)) {
                        return;
                    }

                    AdminService service;
                    if (service.renameCourse(store, course_id, new_name, error_message)) {
                        cout << "Course renamed." << endl;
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

    void showGradeMenu(const DataStore& store) const {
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
