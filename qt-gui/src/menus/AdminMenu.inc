class AdminMenu : public RoleMenu {
public:
    explicit AdminMenu(MenuInterface& interface) : RoleMenu(interface) {
    }

    void show(const DataStore& store, const string& actor) const override {
        while (true) {
            int choice;
            if (!ui.readMenu("Admin menu", {
                {1, "Student management"},
                {2, "Class management"},
                {3, "Course management"},
                {4, "Grade management"},
                {5, "Account management"},
                {6, "Operation logs"},
                {7, "Backup and restore"},
                {0, "Exit"}
            }, choice)) {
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
                    out << "Invalid choice." << endl;
                    break;
            }
        }
    }

private:
    bool showBackupMenu(const DataStore& store, const string& actor) const {
        BackupService service;
        ui.discardLine();

        while (true) {
            int choice;
            if (!ui.readMenu("Backup and restore", {
                {1, "Create backup"},
                {2, "Restore a backup"},
                {0, "Back to admin menu"}
            }, choice, true) || choice == 0) {
                return false;
            }

            string error_message;
            if (choice == 1) {
                string backup_path;
                if (service.createBackup(store, actor, backup_path, error_message)) {
                    out << "Backup saved to " << backup_path << endl;
                    ui.showArtifact(backup_path);
                    logOperation(store, actor, Role::Admin, "CREATE_BACKUP", backup_path);
                } else {
                    out << error_message << endl;
                }
            } else if (choice == 2) {
                string number;
                if (!ui.readInput("Backup number (e.g. 1 for backups/backup_1): ", number)) {
                    return false;
                }

                string confirmation;
                if (!ui.readInput("Restoring will replace current system data. Type yes to continue: ", confirmation, InputMode::Confirm)) {
                    return false;
                }
                if (confirmation != "yes") {
                    out << "Restore cancelled." << endl;
                    continue;
                }

                string safety_backup;
                if (service.restoreBackup(store, actor, number, safety_backup, error_message)) {
                    out << "Data restored. Safety backup: " << safety_backup << endl;
                    ui.showArtifact(safety_backup);
                    logOperation(store, actor, Role::Admin, "RESTORE_BACKUP", "backup_" + number);
                    out << "Sign in again to continue." << endl;
                    return true;
                }
                out << error_message << endl;
            } else {
                out << "Invalid choice." << endl;
            }
        }
    }

    void showOperationLogMenu(const DataStore& store, const string& actor) const {
        AdminService service;
        ui.discardLine();

        while (true) {
            int choice;
            if (!ui.readMenu("Operation logs", {
                {1, "Search logs"},
                {2, "Export logs"},
                {3, "Clear logs"},
                {0, "Back to admin menu"}
            }, choice, true) || choice == 0) {
                return;
            }

            string error_message;
            if (choice == 3) {
                string confirmation;
                if (!ui.readInput("Type yes to clear operation logs: ", confirmation, InputMode::Confirm)) {
                    return;
                }
                if (confirmation != "yes") {
                    out << "Clear cancelled." << endl;
                } else if (service.clearOperationLogs(store, actor, error_message)) {
                    out << "Operation logs cleared. The clear action was recorded." << endl;
                } else {
                    out << error_message << endl;
                }
                continue;
            }

            if (choice != 1 && choice != 2) {
                out << "Invalid choice." << endl;
                continue;
            }

            string keyword;
            if (!ui.readInput("Keyword (Enter for all): ", keyword)) {
                return;
            }

            string operation;
            if (choice == 1) {
                vector<string> records;
                if (!service.searchOperationLogs(store, actor, keyword, records, error_message)) {
                    out << error_message << endl;
                    continue;
                }

                if (records.empty()) {
                    out << "No matching operation logs." << endl;
                } else {
                    out << "Time\tUsername\tRole\tOperation\tDetails\n";
                    for (const string& record : records) {
                        out << record << '\n';
                    }
                }
                operation = "SEARCH_OPERATION_LOGS";
            } else {
                string report_path;
                if (!service.exportOperationLogs(store, actor, keyword, report_path, error_message)) {
                    out << error_message << endl;
                    continue;
                }
                out << "Logs saved to " << report_path << endl;
                ui.showArtifact(report_path);
                operation = "EXPORT_OPERATION_LOGS";
            }

            logOperation(store, actor, Role::Admin, operation, "Operation log access");
        }
    }



    void showStudentMenu(const DataStore& store, const string& actor) const {
       while (true) {

        int choice;
        if (!ui.readMenu("Student management", {
            {1, "View all students"},
            {2, "Add a student"},
            {3, "Edit a student"},
            {4, "Delete a student"},
            {0, "Back to admin menu"}
        }, choice)) {
            return;
        }

        switch (choice) {
            case 0:
                return;

            case 1: {
                vector<Student> students;
                if (!store.loadStudents("data/students.txt", students)) {
                    out << "Could not load student profiles." << endl;
                    break;
                }

                logOperation(store, actor, Role::Admin, "VIEW_STUDENTS",
                             "count=" + to_string(students.size()));
                if (students.empty()) {
                    out << "No students found." << endl;
                    break;
                }

                vector<vector<string>> rows;
                for (const Student& student : students) {
                    rows.push_back({student.student_id, student.name, student.class_id});
                }
                ui.showTable({"Student ID", "Name", "Class"}, rows);
                break;
            }

            case 2: {
                Student new_student;
                string error_message;

                ui.discardLine();

                out << "Enter each field without spaces.\n";
                if (!ui.readForm({
                    {"Existing student username: ", new_student.username},
                    {"Student ID: ", new_student.student_id},
                    {"Name: ", new_student.name},
                    {"Gender: ", new_student.gender},
                    {"Year: ", new_student.grade},
                    {"Class ID: ", new_student.class_id},
                    {"Contact: ", new_student.contact}
                })) {
                    return;
                }

                AdminService service;
                if (service.addStudent(store, new_student, error_message)) {
                    out << "Student added." << endl;
                    logOperation(store, actor, Role::Admin, "ADD_STUDENT",
                                 "student=" + new_student.student_id);
                } else {
                    out << error_message << endl;
                }
                break;
            }

            case 3: {
                Student changes;
                string error_message;

                ui.discardLine();

                if (!ui.readInput("Student ID to edit: ", changes.student_id)) {
                    return;
                }
                if (changes.student_id.empty()) {
                out << "Enter a student ID." << endl;
                break;
                }

                out << "Press Enter to keep the current value.\n";

                if (!ui.readForm({
                    {"New name: ", changes.name},
                    {"New gender: ", changes.gender},
                    {"New year: ", changes.grade},
                    {"New class ID: ", changes.class_id},
                    {"New contact: ", changes.contact}
                })) {
                    return;
                }

                AdminService service;
                if (service.editStudent(store, changes, error_message)) {
                out << "Student updated." << endl;
                logOperation(store, actor, Role::Admin, "EDIT_STUDENT", "student=" + changes.student_id);
                } else {
                out << error_message << endl;
                }
                break;
            }

            case 4: {
                string student_id;
                string confirmation;
                string error_message;

                ui.discardLine();

                if (!ui.readInput("Student ID to delete: ", student_id)) {
                    return;
                }

                if (!ui.readInput("Delete " + student_id + "? Type yes to confirm: ", confirmation, InputMode::Confirm)) {
                    return;
                }

                if (confirmation != "yes") {
                    out << "Deletion cancelled." << endl;
                    break;
                }

                AdminService service;
                if (service.deleteStudent(store, student_id, error_message)) {
                    out << "Student deleted." << endl;
                    logOperation(store, actor, Role::Admin, "DELETE_STUDENT", "student=" + student_id);
                } else {
                    out << error_message << endl;
                }
                break;
            }

            default:
                out << "Invalid choice." << endl;
                break;
        }
    }
}

    void showClassMenu(const DataStore& store, const string& actor) const {
        while (true) {
            int choice;
            if (!ui.readMenu("Class management", {
                {1, "View all classes"},
                {2, "Add a class"},
                {3, "Rename a class"},
                {4, "Delete a class"},
                {0, "Back to admin menu"}
            }, choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: {
                    vector<ClassInfo> classes;
                    if (!store.loadClasses(classes)) {
                        out << "Could not load classes." << endl;
                        break;
                    }

                    logOperation(store, actor, Role::Admin, "VIEW_CLASSES",
                                 "count=" + to_string(classes.size()));
                    if (classes.empty()) {
                        out << "No classes found." << endl;
                        break;
                    }

                    vector<vector<string>> rows;
                    for (const ClassInfo& class_info : classes) {
                        rows.push_back({class_info.class_id, class_info.class_name});
                    }
                    ui.showTable({"Class ID", "Name"}, rows);
                    break;
                }

                case 2: {
                    ClassInfo new_class;
                    string error_message;
                    ui.discardLine();

                    if (!ui.readForm({
                        {"Class ID: ", new_class.class_id},
                        {"Class name (no spaces): ", new_class.class_name}
                    })) {
                        return;
                    }

                    AdminService service;
                    if (service.addClass(store, new_class, error_message)) {
                        out << "Class added." << endl;
                        logOperation(store, actor, Role::Admin, "ADD_CLASS", "class=" + new_class.class_id);
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }
                case 3: {
                    string class_id;
                    string new_name;
                    string error_message;

                    ui.discardLine();

                    if (!ui.readForm({
                        {"Class ID: ", class_id},
                        {"New class name (no spaces): ", new_name}
                    })) {
                        return;
                    }

                    AdminService service;
                    if (service.renameClass(store, class_id, new_name, error_message)) {
                        out << "Class renamed." << endl;
                        logOperation(store, actor, Role::Admin, "RENAME_CLASS", "class=" + class_id);
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 4: {
                    string class_id;
                    string confirmation;
                    string error_message;

                    ui.discardLine();

                    if (!ui.readInput("Class ID: ", class_id)) {
                        return;
                    }

                    if (!ui.readInput("Delete " + class_id + "? Type yes to confirm: ", confirmation, InputMode::Confirm)) {
                        return;
                    }

                    if (confirmation != "yes") {
                        out << "Deletion cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.deleteClass(store, class_id, error_message)) {
                        out << "Class deleted." << endl;
                        logOperation(store, actor, Role::Admin, "DELETE_CLASS", "class=" + class_id);
                    } else {
                        out << error_message << endl;
                    }
                        break;
                }

                default:
                    out << "Invalid choice." << endl;
                    break;
            }
        }
    }

    void showCourseMenu(const DataStore& store, const string& actor) const {
        while (true) {
            int choice;
            if (!ui.readMenu("Course management", {
                {1, "View all courses"},
                {2, "Add a course"},
                {3, "Edit a course"},
                {4, "Delete a course"},
                {0, "Back to admin menu"}
            }, choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: {
                    vector<CourseInfo> courses;
                     if (!store.loadCourses(courses)) {
                        out << "Could not load courses." << endl;
                        break;
                    }

                    logOperation(store, actor, Role::Admin, "VIEW_COURSES",
                                 "count=" + to_string(courses.size()));
                    if (courses.empty()) {
                        out << "No courses found." << endl;
                        break;
                    }

                    vector<vector<string>> rows;
                    for (const CourseInfo& course : courses) {
                        string credits = course.credits > 0.0 ? formatScore(course.credits) : "Not set";
                        rows.push_back({course.course_id, course.course_name, credits});
                    }
                    ui.showTable({"Course ID", "Name", "Credits"}, rows);
                        break;
                }

                case 2: {
                    CourseInfo new_course;
                    string error_message;

                    ui.discardLine();

                    if (!ui.readForm({
                        {"Course ID: ", new_course.course_id},
                        {"Course name (no spaces): ", new_course.course_name}
                    })) {
                        return;
                    }

                    if (!readCourseCredits(ui, new_course.credits, false)) {
                        out << "Course creation cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.addCourse(store, new_course, error_message)) {
                        out << "Course added." << endl;
                        logOperation(store, actor, Role::Admin, "ADD_COURSE",
                                     "course=" + new_course.course_id);
                    } else {
                        out << error_message << endl;
                    }
                        break;
                }

                case 3: {
                    CourseInfo changes;
                    string error_message;

                    ui.discardLine();
                    if (!ui.readForm({
                        {"Course ID: ", changes.course_id},
                        {"New course name (Enter to keep): ", changes.course_name}
                    })) {
                        return;
                    }

                    if (!readCourseCredits(ui, changes.credits, true)) {
                        return;
                    }

                    AdminService service;
                    if (service.editCourse(store, changes, error_message)) {
                        out << "Course updated." << endl;
                        logOperation(store, actor, Role::Admin, "EDIT_COURSE",
                                     "course=" + changes.course_id);
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 4: {
                    string course_id;
                    string confirmation;
                    string error_message;

                    ui.discardLine();

                    if (!ui.readInput("Course ID: ", course_id)) {
                        return;
                    }

                    if (!ui.readInput("Type yes to delete: ", confirmation, InputMode::Confirm)) {
                        return;
                    }

                    if (confirmation != "yes") {
                        out << "Deletion cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.deleteCourse(store, course_id, error_message)) {
                        out << "Course deleted." << endl;
                        logOperation(store, actor, Role::Admin, "DELETE_COURSE", "course=" + course_id);
                    } else {
                        out << error_message << endl;
                    }
                        break;
                }

                default:
                    out << "Invalid choice." << endl;
                    break;
            }
        }
    }

#include "AdminMenu2.inc"
