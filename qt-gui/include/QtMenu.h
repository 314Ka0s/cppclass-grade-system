#pragma once

#include <QMainWindow>
#include <sstream>
#include "MenuInterface.h"

class QCloseEvent;
class QEventLoop;
class QLabel;
class QLineEdit;
class QStackedWidget;
class QTableWidget;
class QTextEdit;
class QVBoxLayout;
class QWidget;

class QtMenu : public QMainWindow, public MenuInterface {
public:
    QtMenu();

    bool readLogin(std::string& username,std::string& password,const std::string& message) override;
    bool readMenu(const std::string& title,std::initializer_list<MenuOption> options,int& choice,bool whole_line) override;
    bool readForm(std::initializer_list<InputField> fields) override;
    void discardLine() override;
    std::ostream& output() override;
    std::ostream& error() override;
    void showGradeOverview(const GradeOverview& overview) override;
    void showTable(const std::vector<std::string>& columns,const std::vector<std::vector<std::string>>& rows) override;
    void showArtifact(const std::string& path) override;
    void startSession(const std::string& username,Role role) override;
    void endSession() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void buildLoginPage();
    void buildWorkspace();
    bool waitForAction();
    void finishAction();
    void clearButtons(QVBoxLayout* layout);
    void clearResult();
    QString displayOutput();
    bool confirm(const QString& prompt,const QString& details);

    QStackedWidget* pages;
    QWidget* login_page;
    QWidget* workspace;
    QLabel* login_message;
    QLineEdit* login_username;
    QLineEdit* login_password;
    QLabel* identity;
    QLabel* menu_title;
    QLabel* result_title;
    std::string session_user;
    Role session_role = Role::Student;
    QString action_key;
    QLabel* breadcrumb;
    QWidget* shortcuts;
    QWidget* search_bar;
    QLineEdit* search;
    QLabel* table_count;
    QVBoxLayout* footer;
    QVBoxLayout* menu_buttons;
    QVBoxLayout* artifact_buttons;
    QWidget* grade_overview;
    QLabel* grade_total;
    QLabel* grade_average;
    QLabel* grade_gpa;
    QLabel* grade_rank;
    QTextEdit* result_text;
    QTableWidget* result_table;

    std::ostringstream messages;
    QEventLoop* active_wait = nullptr;
    bool closed = false;
    int selected_option = 0;
    QString current_action;
};
