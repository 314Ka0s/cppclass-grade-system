    void showGradeMenu(const DataStore& store, const string& actor) const {
        while (true) {
            int choice;
            if (!ui.readMenu("Grade management", {
                {1, "View all grades"},
                {2, "Add a grade"},
                {3, "Edit a grade"},
                {4, "Delete a grade"},
                {0, "Back to admin menu"}
            }, choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: {
                    vector<Grade> grades;
                    if (!store.loadGrades("data/grades.txt", grades)) {
                        out << "Could not load grades." << endl;
                        break;
                    }

                    logOperation(store, actor, Role::Admin, "VIEW_GRADES",
                                 "count=" + to_string(grades.size()));
                    if (grades.empty()) {
                        out << "No grades recorded." << endl;
                        break;
                    }

                    vector<vector<string>> rows;
                    for (const Grade& grade : grades) {
                        rows.push_back({grade.student_id, grade.course_id, formatScore(grade.score)});
                    }
                    ui.showTable({"Student ID", "Course ID", "Score"}, rows);
                    break;
                }

                case 2: {
                    Grade new_grade{};
                    string score_text;
                    string extra;
                    string error_message;

                    ui.discardLine();

                    if (!ui.readForm({
                        {"Student ID: ", new_grade.student_id},
                        {"Course ID: ", new_grade.course_id},
                        {"Score (0-100): ", score_text}
                    })) {
                        return;
                    }

                    istringstream score_input(score_text);
                    if (!(score_input >> new_grade.score) || (score_input >> extra)) {
                        out << "Enter one numeric score." << endl;
                        break;
                    }

                    GradeService service;
                    if (service.addGrade(store, new_grade, error_message)) {
                        out << "Grade added." << endl;
                        logOperation(store, actor, Role::Admin, "ADD_GRADE",
                                     "student=" + new_grade.student_id + " course=" + new_grade.course_id);
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 3: {
                    Grade updated_grade{};
                    string score_text;
                    string extra;
                    string error_message;

                    ui.discardLine();

                    if (!ui.readForm({
                        {"Student ID: ", updated_grade.student_id},
                        {"Course ID: ", updated_grade.course_id},
                        {"New score (0-100): ", score_text}
                    })) {
                        return;
                    }

                    istringstream score_input(score_text);
                    if (!(score_input >> updated_grade.score) || (score_input >> extra)) {
                        out << "Enter one numeric score." << endl;
                        break;
                    }

                    GradeService service;
                    if (service.editGrade(store, updated_grade, error_message)) {
                        out << "Grade updated." << endl;
                        logOperation(store, actor, Role::Admin, "EDIT_GRADE",
                                     "student=" + updated_grade.student_id + " course=" + updated_grade.course_id);
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 4: {
                    string student_id;
                    string course_id;
                    string confirmation;
                    string error_message;

                    ui.discardLine();

                    if (!ui.readForm({
                        {"Student ID: ", student_id},
                        {"Course ID: ", course_id}
                    })) {
                        return;
                    }

                    if (!ui.readInput("Delete grade for " + student_id + " in "
                         + course_id + "? Type yes to confirm: ", confirmation, InputMode::Confirm)) {
                        return;
                    }

                    if (confirmation != "yes") {
                        out << "Deletion cancelled." << endl;
                        break;
                    }

                    GradeService service;
                    if (service.deleteGrade(store, student_id, course_id, error_message)) {
                        out << "Grade deleted." << endl;
                        logOperation(store, actor, Role::Admin, "DELETE_GRADE",
                                     "student=" + student_id + " course=" + course_id);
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

    void showAccountMenu(const DataStore& store, const string& actor) const {
        while (true) {
            int choice;
            if (!ui.readMenu("Account management", {
                {1, "Disable an account"},
                {2, "Reset a password"},
                {3, "Add accounts from file"},
                {4, "Delete accounts from file"},
                {5, "Disable accounts from file"},
                {6, "Add an account"},
                {7, "Delete an account"},
                {0, "Back to admin menu"}
            }, choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: {
                    string username;
                    string confirmation;
                    string error_message;

                    ui.discardLine();
                    if (!ui.readInput("Username to disable: ", username)) {
                        return;
                    }
                    if (username.empty()) {
                        out << "Enter a username." << endl;
                        break;
                    }

                    if (!ui.readInput("Disable " + username + "? Type yes to confirm: ", confirmation, InputMode::Confirm)) {
                        return;
                    }
                    if (confirmation != "yes") {
                        out << "Disable cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.disableAccount(store, username, error_message)) {
                        out << "Account disabled." << endl;
                        logOperation(store, actor, Role::Admin, "DISABLE_ACCOUNT", "target=" + username);
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 2: {
                    string username;
                    string new_password;
                    string confirmation;
                    string error_message;

                    ui.discardLine();
                    if (!ui.readInput("Username to reset: ", username)) {
                        return;
                    }
                    if (username.empty()) {
                        out << "Enter a username." << endl;
                        break;
                    }

                    if (!ui.readInput("New password (no spaces): ", new_password, InputMode::Password)) {
                        return;
                    }
                    if (!ui.readInput("Reset password for " + username + "? Type yes to confirm: ", confirmation, InputMode::Confirm)) {
                        return;
                    }
                    if (confirmation != "yes") {
                        out << "Password reset cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.resetPassword(store, username, new_password, error_message)) {
                        out << "Password reset." << endl;
                        logOperation(store, actor, Role::Admin, "RESET_PASSWORD", "target=" + username);
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 3: {
                    string filename;
                    string confirmation;
                    string error_message;

                    ui.discardLine();
                    if (!ui.readInput("Account list file: ", filename, InputMode::File)) {
                        return;
                    }
                    if (filename.empty()) {
                        out << "Enter a file path." << endl;
                        break;
                    }

                    if (!ui.readInput("Import accounts from " + filename + "? Type yes to confirm: ", confirmation, InputMode::Confirm)) {
                        return;
                    }
                    if (confirmation != "yes") {
                        out << "Account import cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.addAccountsFromFile(store, filename, error_message)) {
                        out << "Accounts added." << endl;
                        logOperation(store, actor, Role::Admin, "IMPORT_ACCOUNTS", "Account list processed");
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 4: {
                    string filename;
                    string confirmation;
                    string error_message;

                    ui.discardLine();
                    if (!ui.readInput("Username list file: ", filename, InputMode::File)) {
                        return;
                    }
                    if (filename.empty()) {
                        out << "Enter a file path." << endl;
                        break;
                    }

                    if (!ui.readInput("Delete accounts listed in " + filename + "? Type yes to confirm: ", confirmation, InputMode::Confirm)) {
                        return;
                    }
                    if (confirmation != "yes") {
                        out << "Account deletion cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.deleteAccountsFromFile(store, filename, error_message)) {
                        out << "Accounts deleted." << endl;
                        logOperation(store, actor, Role::Admin, "DELETE_ACCOUNTS", "Account list processed");
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 5: {
                    string filename;
                    string confirmation;
                    string error_message;

                    ui.discardLine();
                    if (!ui.readInput("Username list file: ", filename, InputMode::File)) {
                        return;
                    }
                    if (filename.empty()) {
                        out << "Enter a file path." << endl;
                        break;
                    }

                    if (!ui.readInput("Disable accounts listed in " + filename + "? Type yes to confirm: ", confirmation, InputMode::Confirm)) {
                        return;
                    }
                    if (confirmation != "yes") {
                        out << "Account disabling cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.disableAccountsFromFile(store, filename, error_message)) {
                        out << "Accounts disabled." << endl;
                        logOperation(store, actor, Role::Admin, "DISABLE_ACCOUNTS", "Account list processed");
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 6: {
                    Account account{};
                    string role_choice;
                    string confirmation;
                    string error_message;

                    ui.discardLine();
                    if (!ui.readForm({
                        {"New username: ", account.username},
                        {"Initial password (no spaces): ", account.password, InputMode::Password},
                        {"Account role: ", role_choice, InputMode::AccountRole}
                    })) {
                        break;
                    }
                    if (role_choice == "student") {
                        account.role = Role::Student;
                    } else if (role_choice == "teacher") {
                        account.role = Role::Teacher;
                    } else {
                        out << "Choose a student or teacher role." << endl;
                        break;
                    }

                    if (!ui.readInput("Add account " + account.username + "? Type yes to confirm: ",
                                      confirmation, InputMode::Confirm) || confirmation != "yes") {
                        out << "Account creation cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.addAccount(store, account, error_message)) {
                        out << "Account added." << endl;
                        logOperation(store, actor, Role::Admin, "ADD_ACCOUNT", "target=" + account.username);
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 7: {
                    string username;
                    string confirmation;
                    string error_message;

                    ui.discardLine();
                    if (!ui.readInput("Username to delete: ", username)) {
                        break;
                    }
                    if (username.empty()) {
                        out << "Enter a username." << endl;
                        break;
                    }
                    if (!ui.readInput("Delete account " + username + "? Type yes to confirm: ",
                                      confirmation, InputMode::Confirm) || confirmation != "yes") {
                        out << "Account deletion cancelled." << endl;
                        break;
                    }

                    AdminService service;
                    if (service.deleteAccount(store, username, error_message)) {
                        out << "Account deleted." << endl;
                        logOperation(store, actor, Role::Admin, "DELETE_ACCOUNT", "target=" + username);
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
};
