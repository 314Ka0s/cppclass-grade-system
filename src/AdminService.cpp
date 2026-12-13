#include "AdminService.h"

#include <cmath>
#include <fstream>

using namespace std;


bool AdminService::addStudent(const DataStore& store, const Student& new_student,string& error_message) const {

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

bool AdminService::editStudent(const DataStore& store, const Student& changes,string& error_message) const {
                                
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

bool AdminService::deleteStudent(const DataStore& store, const string& student_id,string& error_message) const {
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

bool AdminService::renameClass(const DataStore& store, const string& class_id,const string& new_name,string& error_message) const {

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

bool AdminService::deleteClass(const DataStore& store, const string& class_id,string& error_message) const {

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

static bool validCourseCredits(double credits) {
    return isfinite(credits) && credits > 0.0;
}

bool AdminService::addCourse(const DataStore& store, const CourseInfo& new_course,string& error_message) const {

    const string whitespace = " \t\r\n\v\f";

    if (new_course.course_id.empty() || new_course.course_name.empty() ||
        new_course.course_id.find_first_of(whitespace) != string::npos ||
        new_course.course_name.find_first_of(whitespace) != string::npos) {
        error_message = "Enter a course ID and name without spaces.";
        return false;
    }

    if (!validCourseCredits(new_course.credits)) {
        error_message = "Credits must be a finite positive number.";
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

bool AdminService::editCourse(const DataStore& store, const CourseInfo& changes,string& error_message) const {
    
    if (changes.course_name.find_first_of(" \t\r\n\v\f") != string::npos) {
        error_message = "Enter a course name without spaces.";
        return false;
    }
    if (changes.credits != 0.0 && !validCourseCredits(changes.credits)) {
        error_message = "Credits must be a finite positive number.";
        return false;
    }
    if (changes.course_name.empty() && changes.credits == 0.0) {
        error_message = "No course changes entered.";
        return false;
    }

    vector<CourseInfo> courses;
    if (!store.loadCourses(courses)) {
        error_message = "Could not load courses.";
        return false;
    }

    for (CourseInfo& course : courses) {
        if (course.course_id == changes.course_id) {
            if (!changes.course_name.empty()) {
                course.course_name = changes.course_name;
            }
            if (changes.credits > 0.0) {
                course.credits = changes.credits;
            }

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

bool AdminService::deleteCourse(const DataStore& store, const string& course_id,string& error_message) const {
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

static size_t findAccountIndex(const vector<Account>& accounts, const string& username,string& error_message) {

    size_t account_index = accounts.size();

    for (size_t i = 0; i < accounts.size(); ++i) {
        if (accounts[i].username != username) {
            continue;
        }
        if (account_index != accounts.size()) {
            error_message = "Multiple accounts found for this username.";
            return accounts.size();
        }
        account_index = i;
    }

    if (account_index == accounts.size()) {
        error_message = "Account not found.";
    }
    return account_index;
}

bool AdminService::disableAccount(const DataStore& store, const string& username,string& error_message) const {
    vector<Account> accounts;
    if (!store.loadAccounts("data/accounts.txt", accounts)) {
        error_message = "Could not load accounts.";
        return false;
    }

    const size_t account_index = findAccountIndex(accounts, username, error_message);
    if (account_index == accounts.size()) {
        return false;
    }

    Account& account = accounts[account_index];
    if (account.role != Role::Student && account.role != Role::Teacher) {
        error_message = "Only student and teacher accounts can be disabled.";
        return false;
    }
    if (!account.enabled) {
        error_message = "Account is already disabled.";
        return false;
    }

    account.enabled = false;
    if (!store.saveAccounts(accounts)) {
        error_message = "Could not save accounts.";
        return false;
    }
    return true;
}

bool AdminService::resetPassword(const DataStore& store, const string& username,const string& new_password,string& error_message) const {
    if (new_password.empty() ||
        new_password.find_first_of(" \t\r\n\v\f") != string::npos) {
        error_message = "Use a non-empty password without spaces.";
        return false;
    }

    vector<Account> accounts;
    if (!store.loadAccounts("data/accounts.txt", accounts)) {
        error_message = "Could not load accounts.";
        return false;
    }

    const size_t account_index = findAccountIndex(accounts, username, error_message);
    if (account_index == accounts.size()) {
        return false;
    }

    accounts[account_index].password = new_password;
    if (!store.saveAccounts(accounts)) {
        error_message = "Could not save accounts.";
        return false;
    }
    return true;
}

bool AdminService::addAccount(const DataStore& store, const Account& new_account,string& error_message) const {

    const string whitespace = " \t\r\n\v\f";
    if (new_account.username.empty() ||
        new_account.username.find_first_of(whitespace) != string::npos) {
        error_message = "Use a non-empty username without spaces.";
        return false;
    }
    if (new_account.password.empty() ||
        new_account.password.find_first_of(whitespace) != string::npos) {
        error_message = "Use a non-empty password without spaces.";
        return false;
    }
    if (new_account.role != Role::Student && new_account.role != Role::Teacher) {
        error_message = "Only student and teacher accounts can be added.";
        return false;
    }

    vector<Account> accounts;
    if (!store.loadAccounts("data/accounts.txt", accounts)) {
        error_message = "Could not load current accounts.";
        return false;
    }

    for (const Account& account : accounts) {
        if (account.username == new_account.username) {
            error_message = "Duplicate username: " + new_account.username;
            return false;
        }
    }

    accounts.push_back(new_account);
    if (!store.saveAccounts(accounts)) {
        error_message = "Could not save accounts.";
        return false;
    }
    return true;
}

bool AdminService::addAccountsFromFile(const DataStore& store, const string& filename,string& error_message) const {

    vector<Account> new_accounts;
    if (!store.loadAccounts(filename, new_accounts)) {
        error_message = "Could not read the account list. Check the file path and format.";
        return false;
    }

    vector<Account> accounts;
    if (!store.loadAccounts("data/accounts.txt", accounts)) {
        error_message = "Could not load current accounts.";
        return false;
    }

    for (const Account& new_account : new_accounts) {
        if (new_account.role != Role::Student && new_account.role != Role::Teacher) {
            error_message = "Only student and teacher accounts can be added.";
            return false;
        }

        for (const Account& account : accounts) {
            if (account.username == new_account.username) {
                error_message = "Duplicate username: " + new_account.username;
                return false;
            }
        }

        accounts.push_back(new_account);
    }

    if (!store.saveAccounts(accounts)) {
        error_message = "Could not save accounts.";
        return false;
    }
    return true;
}

static bool deleteAccounts(const DataStore& store, const vector<string>& usernames,string& error_message) {

    vector<Account> accounts;
    if (!store.loadAccounts("data/accounts.txt", accounts)) {
        error_message = "Could not load current accounts.";
        return false;
    }

    vector<Student> students;
    if (!store.loadStudents("data/students.txt", students)) {
        error_message = "Could not check student profiles.";
        return false;
    }

    for (const string& username : usernames) {
        const size_t account_index = findAccountIndex(accounts, username, error_message);
        if (account_index == accounts.size()) {
            error_message = username + ": " + error_message;
            return false;
        }
        if (accounts[account_index].role == Role::Admin) {
            error_message = "Cannot delete an administrator account: " + username;
            return false;
        }

        for (const Student& student : students) {
            if (student.username == username) {
                error_message = "Student profile still linked to account: " + username;
                return false;
            }
        }

        vector<string> class_ids;
        if (!store.loadTeacherClasses(username, class_ids)) {
            error_message = "Could not check teacher class assignments.";
            return false;
        }
        if (!class_ids.empty()) {
            error_message = "Teacher class assignment still linked to account: " + username;
            return false;
        }

        accounts.erase(accounts.begin() + account_index);
    }

    if (!store.saveAccounts(accounts)) {
        error_message = "Could not save accounts.";
        return false;
    }
    return true;
}

bool AdminService::deleteAccount(const DataStore& store, const string& username,string& error_message) const {
    return deleteAccounts(store, {username}, error_message);
}

bool AdminService::deleteAccountsFromFile(const DataStore& store, const string& filename,string& error_message) const {
    vector<string> usernames;
    if (!store.loadAccountUsernames(filename, usernames)) {
        error_message = "Could not read the username list. Use one username per line.";
        return false;
    }

    return deleteAccounts(store, usernames, error_message);
}

bool AdminService::disableAccountsFromFile(const DataStore& store, const string& filename,string& error_message) const {
    vector<string> usernames;
    if (!store.loadAccountUsernames(filename, usernames)) {
        error_message = "Could not read the username list. Use one username per line.";
        return false;
    }

    vector<Account> accounts;
    if (!store.loadAccounts("data/accounts.txt", accounts)) {
        error_message = "Could not load current accounts.";
        return false;
    }

    for (const string& username : usernames) {
        const size_t account_index = findAccountIndex(accounts, username, error_message);
        if (account_index == accounts.size()) {
            error_message = username + ": " + error_message;
            return false;
        }

        Account& account = accounts[account_index];
        if (account.role != Role::Student && account.role != Role::Teacher) {
            error_message = "Only student and teacher accounts can be disabled: " + username;
            return false;
        }

        account.enabled = false;
    }

    if (!store.saveAccounts(accounts)) {
        error_message = "Could not save accounts.";
        return false;
    }
    return true;
}

static bool canManageOperationLogs(const DataStore& store, const string& actor, string& error_message) {
    vector<Account> accounts;
    if (!store.loadAccounts("data/accounts.txt", accounts)) {
        error_message = "Could not verify administrator access.";
        return false;
    }
    size_t index = findAccountIndex(accounts, actor, error_message);
    if (index == accounts.size() || accounts[index].role != Role::Admin || !accounts[index].enabled) {
        error_message = "Only an enabled administrator can manage operation logs.";
        return false;
    }
    return true;
}

bool AdminService::searchOperationLogs(const DataStore& store, const string& actor,const string& keyword,vector<string>& records,string& error_message) const {
    if (!canManageOperationLogs(store, actor, error_message)) {
        return false;
    }
    if (!store.loadOperationLogs(keyword, records)) {
        error_message = "Could not read operation logs.";
        return false;
    }
    return true;
}

bool AdminService::exportOperationLogs(const DataStore& store, const string& actor,const string& keyword,string& report_path,string& error_message) const {
    vector<string> records;
    if (!searchOperationLogs(store, actor, keyword, records, error_message)) {
        return false;
    }
    if (records.empty()) {
        error_message = "No matching operation logs.";
        return false;
    }

    const filesystem::path export_folder = "exports/admin";
    error_code error;
    filesystem::create_directories(export_folder, error);
    if (error) {
        error_message = "Could not create the export folder.";
        return false;
    }

    int report_number = 1;
    filesystem::path report_folder = export_folder / "logs_1";
    while (!filesystem::create_directory(report_folder, error)) {
        if (error) {
            error_message = "Could not create a log report folder.";
            return false;
        }
        ++report_number;
        report_folder = export_folder / ("logs_" + to_string(report_number));
    }

    const filesystem::path filename = report_folder / "operations.txt";
    ofstream output(filename);
    output << "Time\tUsername\tRole\tOperation\tDetails\n";
    for (const string& record : records) {
        output << record << '\n';
    }
    output.close();
    if (!output) {
        filesystem::remove(filename, error);
        filesystem::remove(report_folder, error);
        error_message = "Could not save the log report.";
        return false;
    }

    report_path = filename.generic_string();
    return true;
}

bool AdminService::clearOperationLogs(const DataStore& store, const string& actor,string& error_message) const {
    if (!canManageOperationLogs(store, actor, error_message)) {
        return false;
    }
    if (!store.clearOperationLogs(actor)) {
        error_message = "Could not clear operation logs.";
        return false;
    }
    return true;
}
