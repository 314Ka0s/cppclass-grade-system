#include "AuthService.h"

using namespace std;

AuthService::AuthService(const vector<Account>& account_list)
    : accounts(account_list) {
}//账号总端初始化

bool AuthService::login(const string& username,const string& password,Role& role) const {
    
    for (const Account& account : accounts) {
        if (account.username == username && account.password == password) {
            role = account.role;//登录成功，返回角色
            return true;
        }
    }//从总端账号中查找匹配的账号

    return false;
}//登录操作

bool AuthService::changePassword(const string& username,
                                const string& old_password,
                                const string& new_password,
                                 const DataStore& store,
                                 string& error_message) {

    if (new_password.empty() ||
        new_password.find_first_of(" \t\r\n") != string::npos) {
        error_message = "Use a non-empty password without spaces.";
        return false;
    }

    vector<Account> updated_accounts = accounts;

    for (Account& account : updated_accounts) {
        if (account.username != username) {
            continue;
        }

        if (account.password != old_password) {
            error_message = "Old password is incorrect.";
            return false;
        }

        account.password = new_password;

        if (!store.saveAccounts(updated_accounts)) {
            error_message = "Could not save the new password.";
            return false;
        }

        accounts.swap(updated_accounts);//交换两份账户数据，更新后的账号总端变成主账号总端
        return true;
    }

    error_message = "Account not found.";
    return false;
}