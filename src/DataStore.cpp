#include "DataStore.h"
#include <fstream>
#include <sstream>
#include <ctime>//处理日期和时间工具
#include <iomanip>//提供控制输出格式工具
#include <limits>

using namespace std;

bool DataStore::loadAccounts(const string& filename, vector<Account>& accounts) const {
    
    ifstream input(filename);
    if (!input) {
        return false;
    }

    vector<Account> loaded_accounts;
    string line;

    while (getline(input, line)) {
        istringstream row(line);
        Account account{};
        string role_text;
        string extra;

        if (!(row >> account.username)) {
            continue; // 跳过空行
        }

        if (!(row >> account.password >> role_text) || (row >> extra)) {
            return false;
        }

        if (role_text == "student") {
            account.role = Role::Student;
        } else if (role_text == "teacher") {
            account.role = Role::Teacher;
        } else if (role_text == "admin") {
            account.role = Role::Admin;
        } else {
            return false;
        }

        loaded_accounts.push_back(account);
    }

    if (input.bad() || loaded_accounts.empty()) {
        return false;
    }

    accounts = loaded_accounts;
    return true;
}

bool DataStore::appendLoginRecord(const string& username) const {

    time_t now = time(nullptr);

    const tm* login_time = localtime(&now);
    if (login_time == nullptr) {
        return false;
    }

    ofstream output("data/login.log", ios::app);
    if (!output) {
        return false;
    }

    output << username << '\t'
           << put_time(login_time, "%Y-%m-%d %H:%M:%S") << '\n';

    output.close();
    return !output.fail();
}

bool DataStore::loadLoginRecords(const string& username,vector<string>& records) const {

    ifstream input("data/login.log");
    if (!input) {
        return false;
    }

    vector<string> loaded_records;
    string line;

    while (getline(input, line)) {
        istringstream row(line);
        string record_username;
        string date;
        string time;

        if (row >> record_username >> date >> time) {
            if (record_username == username) {
                loaded_records.push_back(date + " " + time);
            }
        }
    }

    if (input.bad()) {
        return false;
    }

    records = loaded_records;
    return true;
}

namespace {

struct TeacherClassAssignment {
    string teacher_username;
    string class_id;
};

bool readTeacherClassAssignments(vector<TeacherClassAssignment>& assignments) {
    ifstream input("data/teacher_classes.txt");
    if (!input) {
        return false;
    }

    string line;
    while (getline(input, line)) {
        istringstream row(line);
        TeacherClassAssignment assignment;
        string extra;

        if (!(row >> assignment.teacher_username)) {
            continue;
        }
        if (!(row >> assignment.class_id) || (row >> extra)) {
            return false;
        }

        assignments.push_back(assignment);
    }

    return !input.bad();
}

}

bool DataStore::loadTeacherClasses(const string& username, vector<string>& class_ids) const {

    vector<TeacherClassAssignment> assignments;
    if (!readTeacherClassAssignments(assignments)) {
        return false;
    }

    class_ids.clear();
    for (const TeacherClassAssignment& assignment : assignments) {
        if (assignment.teacher_username == username) {
            class_ids.push_back(assignment.class_id);
        }
    }
    return true;
}

bool DataStore::checkClassTeacherAssignment(const string& class_id,bool& has_teacher) const {
    
    vector<TeacherClassAssignment> assignments;
    if (!readTeacherClassAssignments(assignments)) {
        return false;
    }

    has_teacher = false;
    for (const TeacherClassAssignment& assignment : assignments) {
        if (assignment.class_id == class_id) {
            has_teacher = true;
            break;
        }
    }
    return true;
}

bool DataStore::loadStudents(const string& filename,vector<Student>& students) const {

    ifstream input(filename);
    if (!input) {
        return false;
    }

    vector<Student> loaded_students;
    string line;

    while (getline(input, line)) {
        istringstream row(line);
        Student student;
        string extra;

        if (!(row >> student.username)) {
            continue;
        }

        if (!(row >> student.student_id >> student.name >> student.gender
                  >> student.grade >> student.class_id >> student.contact)
            || (row >> extra)) {
            return false;
        }

        loaded_students.push_back(student);
    }

    if (input.bad()) {
        return false;
    }

    students = loaded_students;
    return true;
}

bool DataStore::saveStudents(const vector<Student>& students) const {
    const string filename = "data/students.txt";
    const string temp_filename = filename + ".tmp";

    ofstream output(temp_filename);
    if (!output) {
        return false;
    }

    for (const Student& student : students) {
        output << student.username << ' '
               << student.student_id << ' '
               << student.name << ' '
               << student.gender << ' '
               << student.grade << ' '
               << student.class_id << ' '
               << student.contact << '\n';
    }

    output.close();

    error_code error;
    if (output) {
        filesystem::rename(temp_filename, filename, error);
        if (!error) {
            return true;
        }
    }

    filesystem::remove(temp_filename, error);
    return false;
}

bool DataStore::loadGrades(const string& filename, vector<Grade>& grades) const {
    ifstream input(filename);
    if (!input) {
        return false;
    }

    vector<Grade> loaded_grades;
    string line;

    while (getline(input, line)) {
        istringstream row(line);
        Grade grade{};
        string extra;

        if (!(row >> grade.student_id)) {
            continue;
        }

        if (!(row >> grade.course_id >> grade.score)
            || (row >> extra)
            || !(grade.score >= 0 && grade.score <= 100)) {
            return false;
        }

        loaded_grades.push_back(grade);
    }

    if (input.bad()) {
        return false;
    }

    grades = loaded_grades;
    return true;
}

bool DataStore::saveGrades(const vector<Grade>& grades) const {
    const string filename = "data/grades.txt";
    const string temp_filename = filename + ".tmp";

    ofstream output(temp_filename);
    if (!output) {
        return false;
    }

    output << setprecision(numeric_limits<double>::max_digits10);
    for (const Grade& grade : grades) {
        output << grade.student_id << ' '
               << grade.course_id << ' '
               << grade.score << '\n';
    }

    output.close();

    error_code error;
    if (output) {
        filesystem::rename(temp_filename, filename, error);
        if (!error) {
            return true;
        }
    }

    filesystem::remove(temp_filename, error);
    return false;
}

bool DataStore::saveAccounts(const vector<Account>& accounts) const {
    const string filename = "data/accounts.txt";
    const string temp_filename = filename + ".tmp";

    ofstream output(temp_filename);
    if (!output) {
        return false;
    }

    for (const Account& account : accounts) {
        string role_text;

        switch (account.role) {
            case Role::Student: 
            role_text = "student"; break;
            case Role::Teacher: 
            role_text = "teacher"; break;
            case Role::Admin:   
            role_text = "admin";   break;
        }

        output << account.username << ' '
               << account.password << ' '
               << role_text << '\n';
    }

    output.close();

    error_code error;
    if (!output) {
        filesystem::remove(temp_filename, error);
        return false;
    }

    filesystem::rename(temp_filename, filename, error);
    if (error) {
        filesystem::remove(temp_filename, error);
        return false;
    }

    return true;
}

bool DataStore::loadClasses(vector<ClassInfo>& classes) const {
    ifstream input("data/classes.txt");
    if (!input) {
        return false;
    }

    vector<ClassInfo> loaded_classes;
    string line;

    while (getline(input, line)) {
        istringstream row(line);
        ClassInfo class_info;
        string extra;

        if (!(row >> class_info.class_id)) {
            continue;
        }

        if (!(row >> class_info.class_name) || (row >> extra)) {
            return false;
        }

        loaded_classes.push_back(class_info);
    }

    if (input.bad()) {
        return false;
    }

    classes = loaded_classes;
    return true;
}

bool DataStore::saveClasses(const vector<ClassInfo>& classes) const {
    const string filename = "data/classes.txt";
    const string temp_filename = filename + ".tmp";

    ofstream output(temp_filename);
    if (!output) {
        return false;
    }

    for (const ClassInfo& class_info : classes) {
        output << class_info.class_id << ' ' << class_info.class_name << '\n';
    }

    output.close();

    error_code error;
    if (output) {
        filesystem::rename(temp_filename, filename, error);
        if (!error) {
            return true;
        }
    }

    filesystem::remove(temp_filename, error);
    return false;
}

bool DataStore::loadCourses(vector<CourseInfo>& courses) const {
    ifstream input("data/courses.txt");
    if (!input) {
        return false;
    }

    vector<CourseInfo> loaded_courses;
    string line;

    while (getline(input, line)) {
        istringstream row(line);
        CourseInfo course;
        string extra;

        if (!(row >> course.course_id)) {
            continue;
        }

        if (!(row >> course.course_name) || (row >> extra)) {
            return false;
        }

        loaded_courses.push_back(course);
    }

    if (input.bad()) {
        return false;
    }

    courses = loaded_courses;
    return true;
}

bool DataStore::saveCourses(const vector<CourseInfo>& courses) const {
    const string filename = "data/courses.txt";
    const string temp_filename = filename + ".tmp";

    ofstream output(temp_filename);
    if (!output) {
        return false;
    }

    for (const CourseInfo& course : courses) {
        output << course.course_id << ' ' << course.course_name << '\n';
    }

    output.close();

    error_code error;
    if (output) {
        filesystem::rename(temp_filename, filename, error);
        if (!error) {
            return true;
        }
    }

    filesystem::remove(temp_filename, error);
    return false;
}