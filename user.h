#ifndef USER_H
#define USER_H

#include <string>
#include <map>
#include <vector>
using namespace std;

class User {
public:
    string currentUser;
    string name;
    string description;
    User() : currentUser("") {}
};

class UserModule {
public:
    void userLogin(User &u, map<string, pair<string,string>> &accounts);
    void runUserModule(User &u, map<string, pair<string,string>> &accounts);

    void composeMessage(User &u, map<string, pair<string,string>> &accounts);
    void inbox(User &u, map<string, pair<string,string>> &accounts);

    void replyMessage(User &u, map<string, pair<string, string> > &accounts, const string &originalMessage);

    void sent(User &u, map<string, pair<string,string>> &accounts);
    void viewAnnouncements(User &u, map<string, pair<string,string>> &accounts);
    void sendMessage(const string &from, const vector<string> &to, const string &subject, const string &body, const string &type);

    void modifyPersonalContents(User &u, map<string, pair<string,string>> &accounts);
    void modifyAccountSecurity(User &u, map<string, pair<string,string>> &accounts);
    void modifyPersonalConnections(User &u, map<string, pair<string,string>> &accounts);

    void browseUsers(User &u, map<string, pair<string,string>> &accounts);
};

#endif // USER_H
