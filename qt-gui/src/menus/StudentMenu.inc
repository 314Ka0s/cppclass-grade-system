class StudentMenu : public RoleMenu {
public:
    StudentMenu(MenuInterface& interface,AuthService& auth_service) : RoleMenu(interface), auth(auth_service) {
    }//构造函数

    void show(const DataStore& store, const string& username) const override {
        while (true) {
            int choice;
            if (!ui.readMenu("Student menu", {
                {1, "Academic records"},
                {2, "Profile and account"},
                {0, "Exit"}
            }, choice)) {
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
                    out << "Invalid choice." << endl;
                    break;
            }
        }
    }

private:
    AuthService& auth;

    void showAcademicMenu(const DataStore& store, const string& username) const {
        StudentService service;

        while (true) {
            int choice;
            if (!ui.readMenu("Academic records", {
                {1, "View my grades"},
                {2, "View my course progress"},
                {3, "Try a different score"},
                {4, "Export my grades"},
                {0, "Back to student menu"}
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

                    Student profile;
                    if (!service.getMyProfile(students, username, profile)) {
                        out << "No profile found for this account." << endl;
                        break;
                    }

                    vector<Grade> grades;
                    if (!store.loadGrades("data/grades.txt", grades)) {
                        out << "Could not load grades." << endl;
                        break;
                    }

                    GradeSummary summary = service.getMyGrades(grades, profile.student_id);
                    logOperation(store, username, Role::Student, "VIEW_GRADES", "student=" + profile.student_id);
                    if (summary.grades.empty()) {
                        out << "No grades recorded." << endl;
                        break;
                    }

                    GradeOverview overview;
                    overview.total = summary.total;
                    overview.average = summary.average;

                    vector<CourseInfo> courses;
                    double gpa = 0.0;
                    if (!store.loadCourses(courses)) {
                        overview.gpa_error = "could not load courses.";
                    } else if (!service.calculateGpa(summary.grades, courses, gpa)) {
                        overview.gpa_error = "course credits are missing.";
                    } else {
                        overview.gpa = formatScore(gpa, true);
                    }

                    GradeService grade_service;
                    vector<RankingEntry> total_ranking = grade_service.getClassRanking(
                        students, grades, profile.class_id, RankingMetric::Total);
                    vector<RankingEntry> average_ranking = grade_service.getClassRanking(
                        students, grades, profile.class_id, RankingMetric::Average);

                    overview.total_rank = grade_service.findStudentRank(total_ranking, profile.student_id);
                    overview.average_rank = grade_service.findStudentRank(average_ranking, profile.student_id);
                    ui.showGradeOverview(overview);

                    vector<vector<string>> rows;
                    for (const Grade& grade : summary.grades) {
                        vector<RankingEntry> course_ranking = grade_service.getClassRanking(
                            students, grades, profile.class_id, RankingMetric::Course, grade.course_id);

                        int rank = grade_service.findStudentRank(course_ranking, profile.student_id);
                        rows.push_back({grade.course_id, formatScore(grade.score), to_string(rank)});
                    }
                    ui.showTable({"Course ID", "Score", "Class rank"}, rows);
                    break;
                }

                case 2: {
                    vector<Student> students;
                    if (!store.loadStudents("data/students.txt", students)) {
                        out << "Could not load student profiles." << endl;
                        break;
                    }

                    Student profile;
                    if (!service.getMyProfile(students, username, profile)) {
                        out << "No profile found for this account." << endl;
                        break;
                    }

                    vector<CourseInfo> courses;
                    if (!store.loadCourses(courses)) {
                        out << "Could not load courses." << endl;
                        break;
                    }

                    if (courses.empty()) {
                        out << "No courses found." << endl;
                        break;
                    }

                    vector<Grade> grades;
                    if (!store.loadGrades("data/grades.txt", grades)) {
                        out << "Could not load grades." << endl;
                        break;
                    }

                    vector<CourseProgress> progress = service.getMyCourseProgress(
                        courses, grades, profile.student_id);
                    logOperation(store, username, Role::Student, "VIEW_COURSE_PROGRESS",
                                 "student=" + profile.student_id);

                    vector<vector<string>> rows;
                    for (const CourseProgress& item : progress) {
                        if (item.status == CourseStatus::NotRecorded) {
                            rows.push_back({item.course_id, item.course_name, "-", "Not recorded"});
                        } else {
                            string status = item.status == CourseStatus::Failed ? "Failed" : "Passed";
                            rows.push_back({item.course_id, item.course_name, formatScore(item.score), status});
                        }
                    }
                    ui.showTable({"Course ID", "Course name", "Score", "Status"}, rows);
                    break;
                }

                case 3: {
                    vector<Student> students;
                    if (!store.loadStudents("data/students.txt", students)) {
                        out << "Could not load student profiles." << endl;
                        break;
                    }

                    Student profile;
                    if (!service.getMyProfile(students, username, profile)) {
                        out << "No profile found for this account." << endl;
                        break;
                    }

                    vector<Grade> grades;
                    if (!store.loadGrades("data/grades.txt", grades)) {
                        out << "Could not load grades." << endl;
                        break;
                    }

                    GradeSummary summary = service.getMyGrades(grades, profile.student_id);
                    if (summary.grades.empty()) {
                        out << "No grades recorded." << endl;
                        break;
                    }

                    out << "Recorded courses:\n";
                    for (const Grade& grade : summary.grades) {
                        out << grade.course_id << ": " << grade.score << '\n';
                    }

                    string course_id;
                    string score_text;
                    ui.discardLine();
                    if (!ui.readForm({
                        {"Course ID: ", course_id},
                        {"Trial score (0-100): ", score_text}
                    })) {
                        return;
                    }

                    istringstream input(score_text);
                    string extra;
                    double new_score = 0.0;
                    if (!(input >> new_score) || (input >> extra)) {
                        out << "Enter one numeric score." << endl;
                        break;
                    }

                    AverageTrial trial;
                    string error_message;
                    if (!service.simulateAverage(summary, course_id, new_score, trial, error_message)) {
                        out << error_message << endl;
                        break;
                    }

                    ostringstream report;
                    report << fixed << setprecision(2)
                           << "Total: " << summary.total << " -> " << trial.total << '\n'
                           << "Average: " << summary.average << " -> " << trial.average << '\n';
                    out << report.str();
                    logOperation(store, username, Role::Student, "SIMULATE_AVERAGE",
                                 "course=" + course_id);
                    break;
                }

                case 4: {
                    vector<Student> students;
                    if (!store.loadStudents("data/students.txt", students)) {
                        out << "Could not load student profiles." << endl;
                        break;
                    }

                    Student profile;
                    if (!service.getMyProfile(students, username, profile)) {
                        out << "No profile found for this account." << endl;
                        break;
                    }

                    vector<Grade> grades;
                    if (!store.loadGrades("data/grades.txt", grades)) {
                        out << "Could not load grades." << endl;
                        break;
                    }

                    string course_id;
                    string report_path;
                    string error_message;

                    ui.discardLine();
                    if (!ui.readInput("Course ID (Enter for all courses): ", course_id)) {
                        return;
                    }

                    if (service.exportMyGrades(profile, grades, course_id, report_path, error_message)) {
                        out << "Report saved to " << report_path << endl;
                        ui.showArtifact(report_path);
                        logOperation(store, username, Role::Student, "EXPORT_GRADES",
                                     "course=" + (course_id.empty() ? "all" : course_id));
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

    void showAccountMenu(const DataStore& store, const string& username) const {
        StudentService service;

        while (true) {
            int choice;
            if (!ui.readMenu("Profile and account", {
                {1, "View my profile"},
                {2, "View my login history"},
                {3, "Change my password"},
                {0, "Back to student menu"}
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

                    Student profile;
                    if (!service.getMyProfile(students, username, profile)) {
                        out << "No profile found for this account." << endl;
                        break;
                    }

                    logOperation(store, username, Role::Student, "VIEW_PROFILE", "student=" + profile.student_id);
                    out << "Student ID: " << profile.student_id << '\n'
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
                        out << "Could not read login history." << endl;
                        break;
                    }

                    logOperation(store, username, Role::Student, "VIEW_LOGIN_HISTORY",
                                 "count=" + to_string(records.size()));
                    if (records.empty()) {
                        out << "No login records." << endl;
                    } else {
                        for (const string& record : records) {
                            out << record << endl;
                        }
                    }
                    break;
                }

                case 3: {
                    string old_password;
                    string new_password;
                    string error_message;

                    if (!ui.readForm({
                        {"Old password: ", old_password, InputMode::PasswordToken},
                        {"New password (no spaces): ", new_password, InputMode::PasswordToken}
                    })) {
                        return;
                    }

                    if (auth.changePassword(username, old_password, new_password,
                                store, error_message)) {
                       out << "Password changed." << endl;
                       logOperation(store, username, Role::Student, "CHANGE_PASSWORD", "Changed own password");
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
