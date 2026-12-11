class TeacherMenu : public RoleMenu {
public:
    TeacherMenu(MenuInterface& interface,AuthService& auth_service) : RoleMenu(interface), auth(auth_service) {
    }

    void show(const DataStore& store, const string& username) const override {
        while (true) {
            int choice;
            if (!ui.readMenu("Teacher menu", {
                {1, "Student management"},
                {2, "Grade management"},
                {3, "Class analysis and reports"},
                {4, "Change my password"},
                {0, "Exit"}
            }, choice)) {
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

                    ui.discardLine();
                    if (!ui.readForm({
                        {"Old password: ", old_password, InputMode::Password},
                        {"New password (no spaces): ", new_password, InputMode::Password}
                    })) {
                        break; // 取消修改密码时留在教师首页
                    }

                    if (auth.changePassword(username, old_password, new_password, store, error_message)) {
                        out << "Password changed." << endl;
                        logOperation(store, username, Role::Teacher, "CHANGE_PASSWORD",
                                     "Changed own password");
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

private:
    AuthService& auth;

    void showStudentMenu(const DataStore& store, const string& username) const {
        TeacherService service;

        while (true) {
            int choice;
            if (!ui.readMenu("Student management", {
                {1, "View students in my classes"},
                {2, "Search students"},
                {3, "Edit a student in my classes"},
                {0, "Back to teacher menu"}
            }, choice)) {
                return;
            }

            switch (choice) {
                case 0:
                    return;

                case 1: {
                    vector<Student> my_students;
                    string error_message;
                    if (!service.getMyStudents(store, username, my_students, error_message)) {
                        out << error_message << endl;
                        break;
                    }

                    logOperation(store, username, Role::Teacher, "VIEW_STUDENTS",
                                 "count=" + to_string(my_students.size()));
                    if (my_students.empty()) {
                        out << "No students found." << endl;
                        break;
                    }

                    vector<vector<string>> rows;
                    for (const Student& student : my_students) {
                        rows.push_back({student.student_id, student.name, student.class_id});
                    }
                    ui.showTable({"Student ID", "Name", "Class"}, rows);
                    break;
                }

                case 2: {
                    string keyword;
                    vector<Student> matches;
                    string error_message;

                    ui.discardLine();
                    if (!ui.readInput("Name or student ID: ", keyword)) {
                        return;
                    }

                    if (!service.searchMyStudents(store, username, keyword, matches, error_message)) {
                        out << error_message << endl;
                        break;
                    }

                    logOperation(store, username, Role::Teacher, "SEARCH_STUDENTS",
                                 "matches=" + to_string(matches.size()));
                    if (matches.empty()) {
                        out << "No matching students in your classes." << endl;
                        break;
                    }

                    vector<vector<string>> rows;
                    for (const Student& student : matches) {
                        rows.push_back({student.student_id, student.name, student.class_id});
                    }
                    ui.showTable({"Student ID", "Name", "Class"}, rows);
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
                        {"New contact: ", changes.contact}
                    })) {
                        return;
                    }

                    if (service.editMyStudent(store, username, changes, error_message)) {
                        out << "Student updated." << endl;
                        logOperation(store, username, Role::Teacher, "EDIT_STUDENT",
                                     "student=" + changes.student_id);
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

    void showGradeMenu(const DataStore& store, const string& username) const {
        TeacherService service;

        while (true) {
            int choice;
            if (!ui.readMenu("Grade management", {
                {1, "Add a grade for my student"},
                {2, "Edit a grade for my student"},
                {3, "Import class grades from text file"},
                {4, "Preview grade change impact"},
                {0, "Back to teacher menu"}
            }, choice)) {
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

                    if (service.addStudentGrade(store, username, new_grade, error_message)) {
                        out << "Grade added." << endl;
                        logOperation(store, username, Role::Teacher, "ADD_GRADE",
                                     "student=" + new_grade.student_id + " course=" + new_grade.course_id);
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 2: {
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

                    if (service.editStudentGrade(store, username, updated_grade, error_message)) {
                        out << "Grade updated." << endl;
                        logOperation(store, username, Role::Teacher, "EDIT_GRADE",
                                     "student=" + updated_grade.student_id + " course=" + updated_grade.course_id);
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 3: {
                    string class_id;
                    string filename;
                    string error_message;
                    size_t imported_count = 0;

                    ui.discardLine();
                    if (!ui.readForm({
                        {"Class ID: ", class_id},
                        {"Grade file path: ", filename, InputMode::File}
                    })) {
                        return;
                    }

                    if (service.importClassGrades(store, username, class_id, filename,
                                                  imported_count, error_message)) {
                        out << "Grades imported: " << imported_count << endl;
                        string details = "class=" + class_id + " count=" + to_string(imported_count);
                        logOperation(store, username, Role::Teacher, "IMPORT_GRADES", details);
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 4: {
                    string class_id;
                    string score_text;
                    string error_message;
                    Grade updated_grade{};

                    ui.discardLine();
                    if (!ui.readForm({
                        {"Class ID: ", class_id},
                        {"Student ID: ", updated_grade.student_id},
                        {"Course ID: ", updated_grade.course_id},
                        {"Trial score (0-100): ", score_text}
                    })) {
                        return;
                    }

                    istringstream input(score_text);
                    string extra;
                    if (!(input >> updated_grade.score) || (input >> extra)) {
                        out << "Enter one numeric score." << endl;
                        break;
                    }

                    GradeImpactPreview preview;
                    if (!service.previewGradeImpact(store, username, class_id, updated_grade, preview, error_message)) {
                        out << error_message << endl;
                        break;
                    }

                    ostringstream report;
                    report << fixed << setprecision(2)
                           << "Score: " << preview.old_score << " -> " << updated_grade.score << '\n'
                           << "Course rank: " << preview.rank_before << " -> " << preview.rank_after << '\n'
                           << "Class pass rate: " << preview.pass_rate_before << "% -> "
                           << preview.pass_rate_after << "%\n"
                           << "Graded students: " << preview.graded_count << '\n';
                    out << report.str();

                    string details = "class=" + class_id + " student=" + updated_grade.student_id +
                                     " course=" + updated_grade.course_id;
                    logOperation(store, username, Role::Teacher, "PREVIEW_GRADE_CHANGE", details);

                    string confirmation;
                    if (!ui.readInput("Type yes to save the new grade: ", confirmation, InputMode::Confirm)) {
                        return;
                    }
                    if (confirmation != "yes") {
                        out << "Grade change cancelled." << endl;
                        break;
                    }

                    if (service.applyGradeImpact(store, username, class_id, updated_grade, preview, error_message)) {
                        out << "Grade updated." << endl;
                        logOperation(store, username, Role::Teacher, "APPLY_PREVIEWED_GRADE", details);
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

    void showAnalysisMenu(const DataStore& store, const string& username) const {
        TeacherService service;

        while (true) {
            int choice;
            if (!ui.readMenu("Class analysis and reports", {
                {1, "View class grade statistics"},
                {2, "View class rankings"},
                {3, "Export class reports"},
                {4, "Export class grade charts"},
                {5, "Class follow-up list"},
                {0, "Back to teacher menu"}
            }, choice)) {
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

                    ui.discardLine();
                    if (!ui.readForm({
                        {"Class ID: ", class_id},
                        {"Course ID: ", course_id}
                    })) {
                        return;
                    }

                    if (!service.getClassCourseStatistics(store, username, class_id, course_id,
                                                          stats, error_message)) {
                        out << error_message << endl;
                        break;
                    }
                    logOperation(store, username, Role::Teacher, "VIEW_STATISTICS",
                                 "class=" + class_id + " course=" + course_id);
                    if (stats.graded_count == 0) {
                        out << "No grades recorded for this class and course." << endl;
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
                    out << report.str();
                    break;
                }

                case 2: {
                    string class_id;
                    int metric_choice;
                    string course_id;
                    string error_message;

                    ui.discardLine();
                    if (!ui.readInput("Class ID: ", class_id)) {
                        return;
                    }

                    if (!ui.readMenu("Ranking type", {
                        {1, "Total"},
                        {2, "Average"},
                        {3, "Single course"}
                    }, metric_choice, true)) {
                        return;
                    }

                    RankingMetric metric = RankingMetric::Total;
                    if (metric_choice == 2) {
                        metric = RankingMetric::Average;
                    } else if (metric_choice == 3) {
                        metric = RankingMetric::Course;
                        if (!ui.readInput("Course ID: ", course_id)) {
                            return;
                        }
                    } else if (metric_choice != 1) {
                        out << "Invalid ranking type." << endl;
                        break;
                    }

                    bool ascending = false;
                    while (true) {
                        vector<RankingEntry> ranking;
                        if (!service.getMyClassRanking(store, username, class_id, metric,
                                                       course_id, ascending, ranking, error_message)) {
                            out << error_message << endl;
                            break;
                        }

                        logOperation(store, username, Role::Teacher, "VIEW_RANKING",
                                     "class=" + class_id + " type=" + to_string(metric_choice) + " course=" + course_id);
                        if (ranking.empty()) {
                            out << "No grades to rank." << endl;
                        } else {
                            out << (ascending ? "Score order: low to high\n" :
                                                  "Score order: high to low\n");
                            vector<vector<string>> rows;
                            for (const RankingEntry& entry : ranking) {
                                rows.push_back({to_string(entry.rank), entry.student_id, formatScore(entry.score, true)});
                            }
                            ui.showTable({"Rank", "Student ID", "Score"}, rows);
                        }

                        int action;
                        if (!ui.readMenu("Class ranking", {
                            {1, "Refresh"},
                            {2, "Reverse score order"},
                            {0, "Back"}
                        }, action, true)) {
                            return;
                        }
                        if (action == 0) {
                            break;
                        }
                        if (action == 2) {
                            ascending = !ascending;
                        } else if (action != 1) {
                            out << "Invalid choice." << endl;
                        }
                    }
                    break;
                }

                case 3: {
                    string class_id;
                    string report_path;
                    string error_message;

                    ui.discardLine();
                    if (!ui.readInput("Class ID: ", class_id)) {
                        return;
                    }

                    if (service.exportClassReports(store, username, class_id, report_path, error_message)) {
                        out << "Reports saved to " << report_path << endl;
                        ui.showArtifact(report_path);
                        logOperation(store, username, Role::Teacher, "EXPORT_CLASS_REPORTS",
                                     "class=" + class_id);
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 4: {
                    string class_id;
                    string course_id;
                    string chart_path;
                    string error_message;

                    ui.discardLine();
                    if (!ui.readForm({
                        {"Class ID: ", class_id},
                        {"Course ID: ", course_id}
                    })) {
                        return;
                    }

                    if (service.exportClassCharts(store, username, class_id, course_id, chart_path, error_message)) {
                        out << "Charts saved to " << chart_path << endl;
                        ui.showArtifact(chart_path);
                        logOperation(store, username, Role::Teacher, "EXPORT_CLASS_CHARTS",
                                     "class=" + class_id + " course=" + course_id);
                    } else {
                        out << error_message << endl;
                    }
                    break;
                }

                case 5: {
                    string class_id;
                    string course_id;
                    string error_message;

                    ui.discardLine();
                    if (!ui.readForm({
                        {"Class ID: ", class_id},
                        {"Course ID: ", course_id}
                    })) {
                        return;
                    }

                    vector<FollowUpEntry> entries;
                    if (!service.getClassFollowUp(store, username, class_id, course_id, entries, error_message)) {
                        out << error_message << endl;
                        break;
                    }
                    string details = "class=" + class_id + " course=" + course_id;
                    logOperation(store, username, Role::Teacher, "VIEW_CLASS_FOLLOW_UP", details);

                    if (entries.empty()) {
                        out << "No students need follow-up." << endl;
                        break;
                    }

                    vector<vector<string>> rows;
                    for (const FollowUpEntry& entry : entries) {
                        string score = entry.has_score ? formatScore(entry.score) : "-";
                        string status = entry.has_score ? "Failed" : "Not recorded";
                        rows.push_back({entry.student_id, entry.name, score, status});
                    }
                    ui.showTable({"Student ID", "Name", "Score", "Status"}, rows);

                    string choice;
                    if (!ui.readInput("Type yes to export this list: ", choice, InputMode::Confirm)) {
                        return;
                    }
                    if (choice == "yes") {
                        string report_path;
                        if (service.exportClassFollowUp(class_id, course_id, entries, report_path, error_message)) {
                            out << "Report saved to " << report_path << endl;
                            ui.showArtifact(report_path);
                            logOperation(store, username, Role::Teacher, "EXPORT_CLASS_FOLLOW_UP", details);
                        } else {
                            out << error_message << endl;
                        }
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
