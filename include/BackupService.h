#pragma once

#include "DataStore.h"

class BackupService {
public:
    bool createBackup(const DataStore& store, const std::string& actor,std::string& backup_path,std::string& error_message) const;//创建备份
    bool restoreBackup(const DataStore& store, const std::string& actor,const std::string& number,std::string& safety_backup,std::string& error_message) const;//恢复备份
};
