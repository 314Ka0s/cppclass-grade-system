#pragma once

#include <initializer_list>
#include <iosfwd>
#include <string>
#include <vector>
#include "Models.h"

enum class InputMode {
    Text,
    Password,
    PasswordToken,
    File,
    Confirm,
    AccountRole
};

struct InputField {
    std::string prompt;
    std::string& value;
    InputMode mode = InputMode::Text;
};

struct MenuOption {
    int number;
    std::string label;
};

struct GradeOverview {
    double total = 0.0;
    double average = 0.0;
    std::string gpa;
    std::string gpa_error;
    int total_rank = 0;
    int average_rank = 0;
};

class MenuInterface {
public:
    virtual ~MenuInterface() = default;

    virtual bool readLogin(std::string& username,std::string& password,const std::string& message) = 0;
    virtual bool readMenu(const std::string& title,std::initializer_list<MenuOption> options,int& choice,bool whole_line = false) = 0;
    virtual bool readForm(std::initializer_list<InputField> fields) = 0;
    virtual void discardLine() = 0;//控制台跳过上一项留下的换行
    virtual std::ostream& output() = 0;
    virtual std::ostream& error() = 0;
    virtual void showGradeOverview(const GradeOverview& overview) = 0;
    virtual void showTable(const std::vector<std::string>& columns,const std::vector<std::vector<std::string>>& rows) = 0;
    virtual void showArtifact(const std::string& path) = 0;
    virtual void startSession(const std::string& username,Role role) = 0;
    virtual void endSession() = 0;

    bool readInput(const std::string& prompt,std::string& value,InputMode mode = InputMode::Text);
};

int runGradeManager(MenuInterface& ui,bool repeat_login = false);
