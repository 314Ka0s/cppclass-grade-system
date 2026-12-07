#include "BackupService.h"

#include <filesystem>
#include <fstream>

using namespace std;

namespace {

struct BackupFile {
    const char* name;
    bool required;
};

const BackupFile files[] = {
    {"accounts.txt", true}, {"students.txt", true}, {"classes.txt", true},
    {"courses.txt", true}, {"grades.txt", true}, {"teacher_classes.txt", true},
    {"login.log", false}, {"operations.log", false}
};

const filesystem::path data_folder = "data";
const filesystem::path backup_root = "backups";
const char* marker = "complete.txt";
const char* backup_format = "student-grade-manager-backup-v1";

bool checkAdministrator(const DataStore& store, const string& actor, string& error_message) {
    vector<Account> accounts;
    if (!store.loadAccounts("data/accounts.txt", accounts)) {
        error_message = "Could not verify administrator access.";
        return false;
    }

    int matches = 0;
    bool enabled_admin = false;
    for (const Account& account : accounts) {
        if (account.username == actor) {
            ++matches;
            enabled_admin = account.enabled && account.role == Role::Admin;
        }
    }
    if (matches != 1 || !enabled_admin) {
        error_message = "Only an enabled administrator can manage backups.";
        return false;
    }
    return true;
}

void removeSnapshot(const filesystem::path& folder) {
    error_code error;
    for (const BackupFile& file : files) {
        filesystem::remove(folder / file.name, error);
    }
    filesystem::remove(folder / marker, error);
    filesystem::remove(folder, error);
}

bool copySnapshot(const filesystem::path& source, const filesystem::path& destination,bool from_live_data, string& error_message, bool* missing_required = nullptr) {

    for (const BackupFile& file : files) {
        error_code error;
        const filesystem::path input = source / file.name;
        const filesystem::path output = destination / file.name;
        bool exists = filesystem::exists(input, error);
        if (!error && !exists && from_live_data) {
            if (!file.required) {
                ofstream empty_log(output, ios::binary);
                empty_log.close();
                if (empty_log) {
                    continue;
                }
            } else if (missing_required != nullptr) {
                *missing_required = true;
                continue;
            }
        } else if (!error && exists && filesystem::is_regular_file(input, error) &&
                   filesystem::copy_file(input, output, error)) {
            continue;
        }
        error_message = "Could not copy " + string(file.name) + ".";
        return false;
    }
    return true;
}

bool saveBackupSnapshot(string& backup_path, string& error_message, bool safety_copy = false) {
    error_code error;
    filesystem::create_directories(backup_root, error);
    if (error) {
        error_message = "Could not create the backups folder.";
        return false;
    }

    int number = 1;
    filesystem::path folder = backup_root / "backup_1";
    while (!filesystem::create_directory(folder, error)) {
        if (error) {
            error_message = "Could not create the backup folder.";
            return false;
        }
        ++number;
        folder = backup_root / ("backup_" + to_string(number));
    }

    bool missing_required = false;
    if (!copySnapshot(data_folder, folder, true, error_message, safety_copy ? &missing_required : nullptr)) {
        removeSnapshot(folder);
        return false;
    }
    ofstream output(folder / marker);
    if (missing_required) {
        output << "Incomplete pre-restore snapshot. A system file was missing.\n";
    } else {
        output << backup_format << '\n';
    }
    output.close();
    if (!output) {
        removeSnapshot(folder);
        error_message = "Could not mark the backup as complete.";
        return false;
    }

    backup_path = folder.generic_string();
    return true;
}

bool validateStagedData(const DataStore& store, const filesystem::path& staging, string& error_message) {
    vector<Account> accounts;
    vector<Student> students;
    vector<Grade> grades;
    if (!store.loadAccounts((staging / "accounts.txt").string(), accounts) ||
        !store.loadStudents((staging / "students.txt").string(), students) ||
        !store.loadGrades((staging / "grades.txt").string(), grades)) {
        error_message = "Invalid accounts, students or grades in the backup.";
        return false;
    }

    for (const Account& account : accounts) {
        if (account.enabled && account.role == Role::Admin) {
            return true;
        }
    }
    error_message = "The backup has no enabled administrator.";
    return false;
}

} // namespace

bool BackupService::createBackup(const DataStore& store, const string& actor,string& backup_path,string& error_message) const {

    if (!checkAdministrator(store, actor, error_message)) {
        return false;
    }
    return saveBackupSnapshot(backup_path, error_message);
}

bool BackupService::restoreBackup(const DataStore& store, const string& actor,const string& number,string& safety_backup,string& error_message) const {
    
    if (!checkAdministrator(store, actor, error_message)) {
        return false;
    }
    if (number.empty() || number[0] == '0' || number.find_first_not_of("0123456789") != string::npos) {
        error_message = "Enter a valid backup number.";
        return false;
    }

    const filesystem::path source = backup_root / ("backup_" + number);
    ifstream mark(source / marker);
    string format;
    if (!getline(mark, format) || format != backup_format) {
        error_message = "Backup not found or incomplete.";
        return false;
    }

    const filesystem::path staging = data_folder / "restore-stage.tmp";
    error_code error;
    if (!filesystem::create_directory(staging, error)) {
        error_message = "Could not create the temporary restore folder.";
        return false;
    }

    if (!copySnapshot(source, staging, false, error_message) ||
        !validateStagedData(store, staging, error_message) ||
        !saveBackupSnapshot(safety_backup, error_message, true)) {
        removeSnapshot(staging);
        return false;
    }

    bool existed[sizeof(files) / sizeof(files[0])] = {};
    for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); ++i) {
        existed[i] = filesystem::exists(data_folder / files[i].name, error);
        if (error) {
            removeSnapshot(staging);
            error_message = "Could not check the current data files.";
            return false;
        }
    }

    size_t restored = 0;
    for (const BackupFile& file : files) {
        filesystem::rename(staging / file.name, data_folder / file.name, error);
        if (error) {
            bool rollback_ok = true;
            for (size_t i = 0; i < restored; ++i) {
                const string name = files[i].name;
                if (existed[i]) {
                    if (!filesystem::copy_file(filesystem::path(safety_backup) / name, staging / name, error)) {
                        rollback_ok = false;
                        continue;
                    }
                    filesystem::rename(staging / name, data_folder / name, error);
                } else {
                    filesystem::remove(data_folder / name, error);
                }
                if (error) {
                    rollback_ok = false;
                }
            }

            removeSnapshot(staging);
            error_message = "Could not restore " + string(file.name) + ". ";
            if (rollback_ok) {
                error_message += "The original data was kept.";
            } else {
                error_message += "Rollback was incomplete. Safety backup: " + safety_backup;
            }
            return false;
        }
        ++restored;
    }

    removeSnapshot(staging);
    return true;
}
