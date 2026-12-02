#pragma once

#include <vector>
#include "Models.h"
#include "DataStore.h"

class AuthService {
public:
    AuthService(const std::vector<Account>& account_list);

    bool login(const std::string& username,
               const std::string& password,
               Role& role) const;//登录操作
    bool changePassword(const std::string& username,
                    const std::string& old_password,
                    const std::string& new_password,
                    const DataStore& store,
                    std::string& error_message);//修改密码操作

private:
    std::vector<Account> accounts;//账号总端
};