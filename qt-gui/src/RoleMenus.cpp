#include <ostream>
#include "MenuInterface.h"
#include <string>
#include <vector>
#include "AuthService.h"
#include "DataStore.h"
#include "StudentService.h"
#include "AdminService.h"
#include "BackupService.h"
#include "GradeService.h"
#include "TeacherService.h"
#include <sstream>
#include <iomanip>
#include <cmath>

using namespace std;

bool MenuInterface::readInput(const string& prompt,string& value,InputMode mode) {
    return readForm({{prompt, value, mode}});
}

class RoleMenu {
public:
    RoleMenu(MenuInterface& interface) : ui(interface), out(ui.output()) {
    }

    virtual void show(const DataStore& store, const string& username) const = 0;

    virtual ~RoleMenu() = default;

protected:
    MenuInterface& ui;
    ostream& out;

    void logOperation(const DataStore& store,const string& username,Role role,const string& operation,const string& details) const;
};

void RoleMenu::logOperation(const DataStore& store, const string& username, Role role, const string& operation, const string& details) const {
    if (!store.appendOperationLog(username, role, operation, details)) {
        ui.error() << "Could not save operation log." << endl;
    }
}

static string formatScore(double value,bool two_decimals = false) {
    ostringstream text;
    if (two_decimals) {
        text << fixed << setprecision(2);
    }
    text << value;
    return text.str();
}

static bool readCourseCredits(MenuInterface& ui,double& credits,bool keep_existing) {
    while (true) {
        string prompt = keep_existing ? "New credits (Enter to keep): " :
                                        "Credits (positive number, Enter to cancel): ";
        string line;
        if (!ui.readInput(prompt, line)) {
            return false;
        }
        if (line.empty()) {
            return keep_existing;
        }

        istringstream input(line);
        double value = 0.0;
        string extra;
        if ((input >> value) && !(input >> extra) && isfinite(value) && value > 0.0) {
            credits = value;
            return true;
        }

        ui.output() << "Enter one positive number, for example 1.5." << endl;
    }
}


// 按角色拆分的菜单类定义，同一编译单元内按顺序包含。
#include "menus/StudentMenu.inc"
#include "menus/TeacherMenu.inc"
#include "menus/AdminMenu.inc"


static void runRoleMenu(const RoleMenu& menu, const DataStore& store,
                 const string& username) {
    menu.show(store, username);
}

int runGradeManager(MenuInterface& ui,bool repeat_login) {
    DataStore store;
    string login_message;

    while (true) {
        vector<Account> accounts;
        if (!store.loadAccounts("data/accounts.txt", accounts)) {
            ui.error() << "Could not load data/accounts.txt." << endl;
            ui.endSession();
            return 1;
        }

        AuthService auth(accounts);
        string username;
        string password;

        if (!ui.readLogin(username, password, login_message)) {
            return 0;
        }

        Role role = Role::Student;
        if (!auth.login(username, password, role)) {
            login_message = "Login failed. Check your username and password.";
            if (!repeat_login) {
                ui.output() << "Login failed." << endl;
                return 0;
            }
            continue;
        }
        login_message.clear();

        if (!store.appendLoginRecord(username)) {
            ui.error() << "Could not save login record." << endl;
        }
        if (!store.appendOperationLog(username, role, "LOGIN", "Signed in")) {
            ui.error() << "Could not save operation log." << endl;
        }

        ui.startSession(username, role);
        switch (role) {
            case Role::Student: {
                StudentMenu menu(ui, auth);
                runRoleMenu(menu, store, username);
                break;
            }

            case Role::Teacher: {
                TeacherMenu menu(ui, auth);
                runRoleMenu(menu, store, username);
                break;
            }

            case Role::Admin: {
                AdminMenu menu(ui);
                runRoleMenu(menu, store, username);
                break;
            }
        }

        ui.endSession();
        if (!repeat_login) {
            return 0;
        }
    }
}
