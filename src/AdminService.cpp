#include "AdminService.h"

using namespace std;


bool AdminService::addStudent(const DataStore& store,
                              const Student& new_student,
                              string& error_message) const {

    const string whitespace = " \t\r\n\v\f";
    const string fields[] = {
        new_student.username, new_student.student_id, new_student.name,
        new_student.gender, new_student.grade, new_student.class_id,
        new_student.contact
    };

    for (const string& field : fields) {
        if (field.empty() || field.find_first_of(whitespace) != string::npos) {
            error_message = "Fill in all student fields without spaces.";
            return false;
        }
    }

    vector<Student> students;
    if (!store.loadStudents("data/students.txt", students)) {
        error_message = "Could not load student profiles.";
        return false;
    }

    for (const Student& student : students) {
        if (student.student_id == new_student.student_id) {
            error_message = "Student ID already exists.";
            return false;
        }
        if (student.username == new_student.username) {
            error_message = "This account already has a student profile.";
            return false;
        }
    }

    vector<ClassInfo> classes;
    if (!store.loadClasses(classes)) {
        error_message = "Could not load classes.";
        return false;
    }

    bool class_found = false;
    for (const ClassInfo& class_info : classes) {
        if (class_info.class_id == new_student.class_id) {
            class_found = true;
            break;
        }
    }
    if (!class_found) {
        error_message = "Class ID not found.";
        return false;
    }

    vector<Account> accounts;
    if (!store.loadAccounts("data/accounts.txt", accounts)) {
        error_message = "Could not load accounts.";
        return false;
    }

    bool student_account_found = false;
    for (const Account& account : accounts) {
        if (account.username == new_student.username && account.role == Role::Student) {
            student_account_found = true;
            break;
        }
    }
    if (!student_account_found) {
        error_message = "Enter an existing student account.";
        return false;
    }

    students.push_back(new_student);
    if (!store.saveStudents(students)) {
        error_message = "Could not save student profiles.";
        return false;
    }

    return true;
}

bool AdminService::editStudent(const DataStore& store,
                               const Student& changes,
                               string& error_message) const {
                                
    const string whitespace = " \t\r\n\v\f";
    const string fields[] = {
        changes.name, changes.gender, changes.grade,
        changes.class_id, changes.contact
    };

    for (const string& field : fields) {
        if (field.find_first_of(whitespace) != string::npos) {
            error_message = "Enter updated fields without spaces.";
            return false;
        }
    }

    vector<Student> students;
    if (!store.loadStudents("data/students.txt", students)) {
        error_message = "Could not load student profiles.";
        return false;
    }

    for (Student& student : students) {
        if (student.student_id != changes.student_id) {
            continue;
        }

        if (!changes.class_id.empty() && changes.class_id != student.class_id) {
            vector<ClassInfo> classes;
            if (!store.loadClasses(classes)) {
                error_message = "Could not load classes.";
                return false;
            }

            bool class_found = false;
            for (const ClassInfo& class_info : classes) {
                if (class_info.class_id == changes.class_id) {
                    class_found = true;
                    break;
                }
            }
            if (!class_found) {
                error_message = "Class ID not found.";
                return false;
            }

            student.class_id = changes.class_id;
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

    error_message = "Student ID not found.";
    return false;
}

bool AdminService::deleteStudent(const DataStore& store,
                                 const string& student_id,
                                 string& error_message) const {
    vector<Student> students;
    if (!store.loadStudents("data/students.txt", students)) {
        error_message = "Could not load student profiles.";
        return false;
    }

    for (size_t i = 0; i < students.size(); ++i) {
        if (students[i].student_id != student_id) {
            continue;
        }

        vector<Grade> grades;
        if (!store.loadGrades("data/grades.txt", grades)) {
            error_message = "Could not check grades.";
            return false;
        }

        for (const Grade& grade : grades) {
            if (grade.student_id == student_id) {
                error_message = "This student still has grade records.";
                return false;
            }
        }

        students.erase(students.begin() + i);
        if (!store.saveStudents(students)) {
            error_message = "Could not save student profiles.";
            return false;
        }

        return true;
    }

    error_message = "Student ID not found.";
    return false;
}

bool AdminService::addClass(const DataStore& store, const ClassInfo& new_class,string& error_message) const {


    const string whitespace = " \t\r\n\v\f";

    if (new_class.class_id.empty() || new_class.class_name.empty() || new_class.class_id.find_first_of(whitespace) != string::npos || new_class.class_name.find_first_of(whitespace) != string::npos) {
        // 班级ID或班级名称为空或包含空格
        error_message = "Enter a class ID and name without spaces.";
        return false;
    }

    vector<ClassInfo> classes;
    if (!store.loadClasses(classes)) {
        error_message = "Could not load classes.";
        return false;
    }

    for (const ClassInfo& class_info : classes) {
        if (class_info.class_id == new_class.class_id) {
            error_message = "Class ID already exists.";
            return false;
        }
    }

    classes.push_back(new_class);
    if (!store.saveClasses(classes)) {
        error_message = "Could not save classes.";
        return false;
    }

    return true;
}

bool AdminService::renameClass(const DataStore& store,
                               const string& class_id,
                               const string& new_name,
                               string& error_message) const {

    if (new_name.empty() || new_name.find_first_of(" \t\r\n\v\f") != string::npos) {
        error_message = "Enter a class name without spaces.";
        return false;
    }

    vector<ClassInfo> classes;
    if (!store.loadClasses(classes)) {
        error_message = "Could not load classes.";
        return false;
    }

    for (ClassInfo& class_info : classes) {
        if (class_info.class_id == class_id) {

            class_info.class_name = new_name;

            if (!store.saveClasses(classes)) {
                error_message = "Could not save classes.";
                return false;
            }

            return true;
        }
    }

    error_message = "Class ID not found.";
    return false;
}

bool AdminService::deleteClass(const DataStore& store,
                              const string& class_id,
                              string& error_message) const {

    vector<ClassInfo> classes;
    if (!store.loadClasses(classes)) {
        error_message = "Could not load classes.";
        return false;
    }

    for (size_t i = 0; i < classes.size(); ++i) {
        if (classes[i].class_id != class_id) {
            continue;
        }

        vector<Student> students;
        if (!store.loadStudents("data/students.txt", students)) {
            error_message = "Could not check student profiles.";
            return false;
        }

        for (const Student& student : students) {
            if (student.class_id == class_id) {
                error_message = "This class still has students.";
                return false;
            }
        }

        bool has_teacher = false;
        if (!store.checkClassTeacherAssignment(class_id, has_teacher)) {
            error_message = "Could not check teacher class assignments.";
            return false;
        }
        if (has_teacher) {
            error_message = "This class is still assigned to a teacher. Unassign it first.";
            return false;
        }

        classes.erase(classes.begin() + i);
        if (!store.saveClasses(classes)) {
            error_message = "Could not save classes.";
            return false;
        }

        return true;
    }

    error_message = "Class ID not found.";
    return false;
}

bool AdminService::addCourse(const DataStore& store,
                             const CourseInfo& new_course,
                             string& error_message) const {

    const string whitespace = " \t\r\n\v\f";

    if (new_course.course_id.empty() || new_course.course_name.empty() ||
        new_course.course_id.find_first_of(whitespace) != string::npos ||
        new_course.course_name.find_first_of(whitespace) != string::npos) {
        error_message = "Enter a course ID and name without spaces.";
        return false;
    }

    vector<CourseInfo> courses;
    if (!store.loadCourses(courses)) {
        error_message = "Could not load courses.";
        return false;
    }

    for (const CourseInfo& course : courses) {
        if (course.course_id == new_course.course_id) {
            error_message = "Course ID already exists.";
            return false;
        }
    }

    courses.push_back(new_course);
    if (!store.saveCourses(courses)) {
        error_message = "Could not save courses.";
        return false;
    }

    return true;
}

bool AdminService::renameCourse(const DataStore& store,
                                const string& course_id,
                                const string& new_name,
                                string& error_message) const {
    if (new_name.empty() ||
        new_name.find_first_of(" \t\r\n\v\f") != string::npos) {
        error_message = "Enter a course name without spaces.";
        return false;
    }

    vector<CourseInfo> courses;
    if (!store.loadCourses(courses)) {
        error_message = "Could not load courses.";
        return false;
    }

    for (CourseInfo& course : courses) {
        if (course.course_id == course_id) {
            course.course_name = new_name;

            if (!store.saveCourses(courses)) {
                error_message = "Could not save courses.";
                return false;
            }

            return true;
        }
    }

    error_message = "Course ID not found.";
    return false;
}

bool AdminService::deleteCourse(const DataStore& store,
                                const string& course_id,
                                string& error_message) const {
    vector<CourseInfo> courses;
    if (!store.loadCourses(courses)) {
        error_message = "Could not load courses.";
        return false;
    }

    for (size_t i = 0; i < courses.size(); ++i) {
        if (courses[i].course_id != course_id) {
            continue;
        }

        vector<Grade> grades;
        if (!store.loadGrades("data/grades.txt", grades)) {
            error_message = "Could not check grades.";
            return false;
        }

        for (const Grade& grade : grades) {
            if (grade.course_id == course_id) {
                error_message = "This course still has grade records.";
                return false;
            }
        }

        courses.erase(courses.begin() + i);
        if (!store.saveCourses(courses)) {
            error_message = "Could not save courses.";
            return false;
        }

        return true;
    }

    error_message = "Course ID not found.";
    return false;
}