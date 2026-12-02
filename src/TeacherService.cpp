#include "TeacherService.h"
#include "GradeService.h"
#include <algorithm>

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

bool TeacherService::searchMyStudents(const DataStore& store, const string& username,const string& keyword, vector<Student>& matches,string& error_message) const {

    if (keyword.empty()) {
        error_message = "Enter a name or student ID keyword.";
        return false;
    }

    vector<Student> my_students;
    if (!getMyStudents(store, username, my_students, error_message)) {
        return false;
    }

    matches.clear();
    for (const Student& student : my_students) {
        if (student.name.find(keyword) != string::npos ||
            student.student_id.find(keyword) != string::npos) {
            matches.push_back(student);//查找关键字，查到则返回开始的位置，否则返回npos
        }
    }

    return true;
}

bool TeacherService::editMyStudent(const DataStore& store, const string& username, const Student& changes, string& error_message) const {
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

bool TeacherService::checkStudentInMyClasses(const DataStore& store, const string& username,const string& student_id, string& error_message) const {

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

bool TeacherService::addStudentGrade(const DataStore& store, const string& username,const Grade& new_grade, string& error_message) const {

    if (!checkStudentInMyClasses(store, username, new_grade.student_id, error_message)) {
        return false;
    }

    GradeService grade_service;
    return grade_service.addGrade(store, new_grade, error_message);
}

bool TeacherService::editStudentGrade(const DataStore& store, const string& username,const Grade& updated_grade, string& error_message) const {
    if (!checkStudentInMyClasses(store, username, updated_grade.student_id, error_message)) {
        return false;
    }

    GradeService grade_service;
    return grade_service.editGrade(store, updated_grade, error_message);
}

bool TeacherService::getClassCourseStatistics(const DataStore& store, const string& username,const string& class_id, const string& course_id,
ClassCourseStatistics& stats, string& error_message) const {
    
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

    ClassCourseStatistics result;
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
