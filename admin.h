#ifndef ADMIN_H
#define ADMIN_H

#include <iostream>
#include <map>
#include <string>
using namespace std;

class AdminModule {
private:
    string adminPasswordFile = "admin_pass.txt";

public:
    void adminLogin(map<string, pair<string,string>>& accounts);
    void runAdminModule(map<string, pair<string,string>>& accounts);

    // Users module
    void usersModule(map<string, pair<string,string>>& accounts);
    void viewUsers(map<string, pair<string,string>>& accounts);
    void modifyUser(map<string, pair<string,string>>& accounts);
    void refreshUserPassword(map<string, pair<string,string>>& accounts);
    void deleteUser(map<string, pair<string,string>>& accounts);
    void unlockUserAccount();

    // Messages module
    void messagesModule(map<string, pair<string,string>>& accounts);
    void viewAllMessages(map<string, pair<string,string>>& accounts);
    void filterMessages(map<string, pair<string,string>>& accounts);
    void deleteMessage(map<string, pair<string,string>>& accounts);

    // Admin password
    void ForgotPassword();
    void changeAdminPassword();
    string loadAdminPassword();
    void saveAdminPassword(const string& newPass);

    // Helpers
    string cipherPassword(const string& pass);
    bool mustChangePassword(const string& uname);
    void clearForceChange(const string& username);
    void forcePasswordChange(const string& username);
    bool isLocked(const string& user);
    bool isValidPassword(const string &pw);

    // File parsing
    bool parseAccountLine(const string& line, string& uname, string& name,
                          string& pass, string& sec, string& desc);

    void replaceDeletedUserInMessages(
        const string& deletedUser,
        map<string, pair<string,string>>& accounts
    );

    string trim(const string &s);

    string RandomSecurityQuestion(const map<string, string>& quiz);
    void loadQuestions(map<string, string>& quiz);
};

#endif
