#include "admin.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <set>
#include <cstdio>
#include <limits>
#include<algorithm>
#include <filesystem>


using namespace std;


// ================= ADMIN LOGIN =================
void AdminModule::adminLogin(map<string, pair<string,string>>& accounts) {
    string pass;
    cout << "Enter Admin Password: ";
    cin >> pass;

    string currentPass = loadAdminPassword();

    if (pass == currentPass) {
        runAdminModule(accounts);
    } else {
        cout << "Wrong password.\n";
    }
}

// ================= MAIN ADMIN MENU =================
void AdminModule::runAdminModule(map<string, pair<string,string>>& accounts) {
    int ch;
    do {
        cout << "\n--- ADMIN MODULE ---\n";
        cout << "1. Users Module\n";
        cout << "2. Messages Module\n";
        cout << "3. Change Admin Password\n";
        cout << "0. Exit\n";
        cout << "Choice: ";
        cin >> ch;
        cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n');

        switch (ch) {
            case 1: usersModule(accounts); break;
            case 2: messagesModule(accounts); break;
            case 3: changeAdminPassword(); break;
        }
    } while (ch != 0);
}

// ================= USERS MODULE =================
void AdminModule::usersModule(map<string, pair<string,string>>& accounts) {
    int ch;
    do {
        cout << "\n--- USERS MODULE ---\n";
        cout << "1. View Users\n";
        cout << "2. Modify User\n";
        cout << "3. Refresh User Account Password\n";
        cout << "4. Delete User\n";
        cout << "5. Unlock User Account\n";
        cout << "0. Back\n";
        cout << "Choice: ";
        cin >> ch;
        cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n');

        switch (ch) {
            case 1: viewUsers(accounts); break;
            case 2: modifyUser(accounts); break;
            case 3: refreshUserPassword(accounts); break;
            case 4: deleteUser(accounts); break;
            case 5: unlockUserAccount(); break;
        }
    } while (ch != 0);
}

// ================= VIEW USERS =================
void AdminModule::viewUsers(map<string, pair<string,string>>& accounts) {
    ifstream in("AccCreated.txt");
    if (!in.is_open()) {
        cout << "No users found.\n";
        return;
    }

    string line;
    bool firstLine = true;

    while (getline(in, line)) {

        if (firstLine) {
            firstLine = false;
            continue;
        }

        if (line.empty()) continue;

        vector<string> parts;
        string token;
        stringstream ss(line);

        while (getline(ss, token, '|')) {
            if (!token.empty())
                parts.push_back(token);
        }

        // username|name|password|secAnswer|description|
        if (parts.size() < 5) continue;

        string username = parts[0];
        string name     = parts[1];
        string password = parts[2];
        string desc     = parts[4];

        cout << "\nName: " << name;
        cout << "\nUsername: " << username;
        cout << "\nPassword: " << cipherPassword(password);
        cout << "\nDescription: " << desc;

        // -------- CONNECTIONS --------
        cout << "\nConnections: ";
        ifstream c("connections_" + username + ".txt");
        if (!c) {
            cout << "None";
        } else {
            string x;
            bool has = false;
            while (c >> x) {
                cout <<" "<< x <<endl;
                has = true;
            }
            if (!has) cout << "None";
        }

        // -------- STATUS --------
        cout << "\nStatus: " << (isLocked(username) ? "LOCKED" : "UNLOCKED");
        cout << "\n-------------------------\n";
    }

    in.close();
}

void AdminModule::modifyUser(map<string, pair<string,string>>& accounts) {
    system("cls");

    ifstream file("AccCreated.txt");
    if (!file.is_open()) {
        cout << "No users found.\n";
        system("pause");
        return;
    }

    vector<string> users;
    string line;
    while (getline(file, line)) {
        if (line.empty())
            continue;
        if (line.rfind("USERNAME|", 0) == 0)
            continue;
        users.push_back(line);
    }
    file.close();

    if (users.empty()) {
        cout << "No users available.\n";
        system("pause");
        return;
    }

    cout << "------------- Registered Users -------------\n";
    for (int i = 0; i < users.size(); i++) {
        size_t p1 = users[i].find('|');
        size_t p2 = users[i].find('|', p1 + 1);

        string username = users[i].substr(0, p1);
        string name = users[i].substr(p1 + 1, p2 - p1 - 1);
        cout << i + 1 << ". " << name << " (" << username << ")" << endl;
    }

    int choice;
    do {
        cout << "\nSelect # of user to modify (0 to cancel): ";
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n');
            choice = -1;
        }
        cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n');
    } while (choice < 0 || choice > users.size());


    if (choice == 0) return;



    string space = users[choice - 1];
    size_t p1 = space.find('|');
    size_t p2 = space.find('|', p1 + 1);
    size_t p3 = space.find('|', p2 + 1);
    size_t p4 = space.find('|', p3 + 1);

    string username = space.substr(0, p1);
    string name = space.substr(p1 + 1, p2 - p1 - 1);
    string password = space.substr(p2 + 1, p3 - p2 - 1);
    string sec = space.substr(p3 + 1, p4 - p3 - 1);
    string desc = space.substr(p4 + 1);

    string oldUsername = username;

    cout << "\n--- Current Info ---\n";
    cout<<endl;
    cout << "Name: " << name << endl;
    cout << "Username: " << username << endl;
    cout << "Description: " << desc << endl;

    cout << "\n(Leave blank to keep current value)\n";

    string input;
    cout << "New Name: ";
    getline(cin, input);
    if (!input.empty()) name = input;

    cout << "New Username: ";
    getline(cin, input);
    if (!input.empty()) username = input;

    cout << "New Description: ";
    getline(cin, input);
    if (!input.empty())
        desc = input;

    vector<string> connections;

    ifstream connIn("connections_" + username + ".txt");
    string c;
    while (connIn >> c) {
        if (!c.empty()) {
            connections.push_back(c);
        }
    }
    connIn.close();
    char opt;
    cout << "\nModify personal connections? (y/n): ";
    cin >> opt;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    if (opt == 'y' || opt == 'Y') {
        while (true) {
            cout << "\n--- Current Connections ---\n";
            cout<<endl;
            if (connections.empty()) {
                cout<<"No connections."<<endl;
            }
            for (int i = 0; i < connections.size(); i++)
                cout << i + 1 << ". " << connections[i] << endl;

            cout << "\n1. Add\n2. Remove\n3. Done\nChoice: ";
            int ch;
            cin >> ch;
            cin.ignore();

            if (ch == 1) {
                int c;
                cout<<"1. Add via input username."<<endl;
                cout<<"2. Select user from list."<<endl;
                cout<<endl;
                cout<<"Choice: ";
                cin>>c;
                cin.ignore();
                if (c == 1) { // manual input
                    string addUser;
                    cout << "Username to add: ";
                    getline(cin, addUser);
                    if (!addUser.empty() && addUser != username &&
                        find(connections.begin(), connections.end(), addUser) == connections.end()) {
                        connections.push_back(addUser);
                        cout << addUser << " added successfully.\n";
                        } else {
                            cout << "Invalid or duplicate username.\n";
                        }
                }
                else if (c == 2) { // select from list
                    vector<string> available;
                    cout << "\nAvailable users to add:\n";
                    for (int i = 0; i < users.size(); i++) {
                        size_t p1 = users[i].find('|');
                        string uname = users[i].substr(0, p1);
                        if (uname != username && find(connections.begin(), connections.end(), uname) == connections.end()) {
                            available.push_back(uname);
                            cout << available.size() << ". " << uname << endl;
                        }
                    }

                    int sel;
                    cout << "Select user number to add: ";
                    cin >> sel;
                    cin.ignore();
                    if (sel >= 1 && sel <= (int)available.size()) {
                        connections.push_back(available[sel - 1]);
                        cout << available[sel - 1] << " added successfully.\n";
                    } else {
                        cout << "Invalid selection.\n";
                    }
                }

            } else if (ch == 2 && !connections.empty()) {
                int r;
                cout<<"1. Remove via input username."<<endl;
                cout<<"2. Select user from list."<<endl;
                cout<<endl;
                cout<<"Choice: ";
                cin>>r;
                cin.ignore();
                if (r == 1) {
                    string remUser;
                    cout << "Username to remove: ";
                    getline(cin, remUser);
                    auto it = find(connections.begin(), connections.end(), remUser);
                    if (it != connections.end()) {
                        connections.erase(it);
                        cout << remUser << " removed successfully.\n";
                    } else {
                        cout << "Username not found in connections.\n";
                        break;
                    }
                }
                else if (r == 2) {
                    for (int i = 0; i < connections.size(); i++)
                        cout << i + 1 << ". " << connections[i] << endl;

                    int sel;
                    cout << "Select user number to remove: ";
                    cin >> sel;
                    cin.ignore();
                    if (sel >= 1 && sel <= (int)connections.size()) {
                        cout << connections[sel - 1] << " removed successfully.\n";
                        connections.erase(connections.begin() + sel - 1);
                    } else {
                        cout << "Invalid selection.\n";

                    }
                }

            } else break;
        }
    }
    ofstream profileOut("profile_" + username + ".txt");
    profileOut << name << "\n" << desc << endl;

    profileOut.close();
    ofstream connOut("connections_" + username + ".txt");
    for (auto& c : connections) connOut << c << endl;
    connOut.close();

    if (username != oldUsername) {
        rename(("profile_" + oldUsername + ".txt").c_str(), ("profile_" + username + ".txt").c_str());
        rename(("connections_" + oldUsername + ".txt").c_str(), ("connections_" + username + ".txt").c_str());
        accounts[username] = accounts[oldUsername];
        accounts.erase(oldUsername);
    }
    ofstream temp("temp.txt");
    for (int i = 0; i < users.size(); i++) {
        if (i == choice - 1)
            temp << name << "|" << username << "|" << password << "|" << sec << "|" << desc << endl;
        else
            temp << users[i] << endl;
    }
    temp.close();
    remove("AccCreated.txt");
    rename("temp.txt", "AccCreated.txt");

    cout << "\nUser modified successfully.\n";
    system("pause");
}

void AdminModule::refreshUserPassword(map<string, pair<string,string>>& accounts) {
    const string DEFAULT_PASSWORD = "H@ppy4e@r";
    ifstream reqFile("PasswordResetRequests.txt");
    vector<string> requests;
    string uname;

    while (getline(reqFile, uname)) {
        if (!uname.empty())
            requests.push_back(uname);
    }
    reqFile.close();
    if (requests.empty()) {
        cout << "No password reset requests.\n";
        system("pause");
        return;
    }
    cout << "----------- PASSWORD RESET REQUESTS -----------\n\n\n";
    for (int i = 0; i < requests.size(); i++)
        cout << i + 1 << ". " << requests[i] << endl;

    int choice;
    cout << "\nSelect user to reset password (0 to cancel): ";
    cin >> choice;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    if (choice < 1 || choice > requests.size())
        return;
    string targetUser = requests[choice - 1];
    ifstream in("AccCreated.txt");
    ofstream out("temp.txt");

    string line;
    bool found = false;

    while (getline(in, line)) {
        size_t p1 = line.find('|');
        size_t p2 = line.find('|', p1 + 1);
        size_t p3 = line.find('|', p2 + 1);

        string username = line.substr(0,p1);

        if (username == targetUser) {
            out << line.substr(0, p2 + 1)<< DEFAULT_PASSWORD<< line.substr(p3) << endl;
            found = true;
        } else {
            out << line << endl;
        }
    }

    in.close();
    out.close();

    if (!found) {
        cout << "User not found.\n";
        system("pause");
        return;
    }
    remove("AccCreated.txt");
    rename("temp.txt", "AccCreated.txt");

    ofstream force("ForceChange.txt", ios::app);
    force << targetUser << endl;
    force.close();

    ofstream clear("PasswordResetRequests.txt",ios::trunc );
    for (int i = 0; i < requests.size(); i++) {
        if (i != choice - 1)
            clear << requests[i] << endl;
    }
    clear.close();

    cout << "\nPassword reset successful!\n";
    cout << "Default Password: " << DEFAULT_PASSWORD << endl;
    cout << "User MUST change password on next login.\n";
    system("pause");
}

void AdminModule::ForgotPassword() {

    string inputUser, inputAnswer;
    cout << "\n\t\t\t\tFORGOT PASSWORD\n\n";

    cout << "Enter username: ";
    cin >> inputUser;
    cin.ignore();

    ifstream acc("AccCreated.txt");
    if (!acc.is_open()) {
        cout << "Account file not found.\n";
        return;
    }
    vector<string> records;
    string line;
    bool found = false;

    while (getline(acc, line)) {
        if (!line.empty()) records.push_back(line);
        size_t p1 = line.find('|');
        size_t p2 = line.find('|', p1 + 1);
        size_t p3 = line.find('|', p2 + 1);
        size_t p4 = line.find('|', p3 + 1);

        if (p1 == string::npos || p2 == string::npos || p3 == string::npos || p4 == string::npos)
            continue;
        string username = line.substr(0, p1);
        if (username == inputUser)
            found = true;
    }
    acc.close();

    if (!found) {
        cout << "Username not found.\n";
        system("pause");
        return;
    }
    map<string, string> quiz;
    loadQuestions(quiz);
    string randomQ = RandomSecurityQuestion(quiz);

    cout << "\nAnswer this security question to reset your password:\n";
    cout << randomQ << "\nAnswer: ";
    getline(cin, inputAnswer);

    if (quiz[randomQ] != inputAnswer) {
        cout << "Incorrect answer. Returning to main menu...\n";
        system("pause");
        return;
    }

    cout << "Correct answer!\n";

    ifstream reqCheck("PasswordResetRequests.txt");
    string reqUser;
    bool exists = false;

    if (!reqCheck.is_open()) {
        cout << "Password reset request file not found. A new one will be created.\n";
    } else {
        while (getline(reqCheck, reqUser)) {
            if (reqUser == inputUser) {
                exists = true;
                cout << "Password reset request already exists.\n";
                system("pause");
                reqCheck.close();
                return;
            }
        }
        reqCheck.close();
    }

    if (!exists) {
        ofstream req("PasswordResetRequests.txt", ios::app);
        if (!req.is_open()) {
            cout << "Unable to open request file.\n";
        } else {
            req <<inputUser<<endl;
            req.close();
            cout<<endl;
            cout << "\nPassword reset request sent successfully.\n";
            cout << "Please wait for the administrator to reset your password.\n";
        }
    }system("pause");
}


void AdminModule::deleteUser(map<string, pair<string,string>>& accounts) {
    string target;
    cout << "Enter username to delete: ";
    cin >> target;

    if (!accounts.count(target)) {
        cout << "User not found.\n";
        return;
    }

    ifstream in("AccCreated.txt");
    ofstream out("temp.txt");

    string line;
    bool deleted = false;

    while (getline(in, line)) {
        if (line.empty()) continue;

        // ----- ALWAYS PRESERVE HEADER -----
        if (line.rfind("USERNAME|", 0) == 0) {
            out << line << '\n';
            continue;
        }

        stringstream ss(line);
        string uname;
        getline(ss, uname, '|');

        // ----- TRIM WHITESPACE -----
        uname.erase(0, uname.find_first_not_of(" \t\r\n"));
        uname.erase(uname.find_last_not_of(" \t\r\n") + 1);

        if (uname == target) {
            deleted = true;
            continue; // Skip user in account list
        }

        out << line << '\n';
    }

    in.close();
    out.close();

    if (!deleted) {
        remove("temp.txt");
        cout << "User not found in file.\n";
        return;
    }

    remove("AccCreated.txt");
    rename("temp.txt", "AccCreated.txt");

    // ----- UPDATE MESSAGES TO SHOW DELETED USER -----
    replaceDeletedUserInMessages(target, accounts);

    // ----- REMOVE USER FILES -----
    remove(("profile_" + target + ".txt").c_str());
    remove(("connections_" + target + ".txt").c_str());
    remove((target + "_inbox.txt").c_str());
    remove((target + "_sent.txt").c_str());

    // ----- REMOVE FROM OTHER USERS' CONNECTION LISTS -----
    for (auto &acc : accounts) {
        ifstream conIn("connections_" + acc.first + ".txt");
        if (!conIn) continue;


        set<string> conns;
        string name;
        while (conIn >> name)
            if (name != target)
                conns.insert(name);
        conIn.close();

        ofstream conOut("connections_" + acc.first + ".txt");
        for (auto &x : conns)
            conOut << x << endl;
        conOut.close();
    }

    accounts.erase(target);

    cout << "User '" << target << "' deleted successfully. Messages will show as DELETED USER.\n";
}



// ================= MESSAGES MODULE =================
void AdminModule::messagesModule(map<string, pair<string,string>> &accounts) {
    int ch;
    do {
        cout << "\n--- MESSAGES MODULE ---\n";
        cout << "1. View All Messages\n";
        cout << "2. Filter Messages\n";
        cout << "3. Delete Message\n";
        cout << "0. Back\n";
        cout << "Choice: ";

        if (!(cin >> ch)) { cin.clear(); cin.ignore(10000,'\n'); ch=-1; } else cin.ignore(10000,'\n');

        switch(ch) {
            case 1: viewAllMessages(accounts); break;
            case 2: filterMessages(accounts); break;
            case 3: deleteMessage(accounts); break;
            case 0: break;
            default: cout << "Invalid choice.\n"; break;
        }
    } while(ch!=0);
}

// ================= VIEW ALL MESSAGES =================
// Robust viewAllMessages: supports single-line and multi-line message formats
void AdminModule::viewAllMessages(map<string, pair<string, string>> &accounts) {
    cout << "\n--- ALL MESSAGES ---\n";

    auto trimLocal = [](const string& s) {
        const char* ws = " \t\n\r\f\v";
        size_t start = s.find_first_not_of(ws);
        if (start == string::npos) return string("");
        size_t end = s.find_last_not_of(ws);
        return s.substr(start, end - start + 1);
    };

    // load usernames from AccCreated.txt (authoritative)
    set<string> fileUsers;
    ifstream accFile("AccCreated.txt");
    if (accFile) {
        string line;
        bool firstLine = true;
        while (getline(accFile, line)) {
            if (firstLine) { firstLine = false; continue; }
            if (line.empty()) continue;
            size_t p = line.find('|');
            string uname = (p == string::npos) ? line : line.substr(0, p);
            uname = trimLocal(uname);
            if (!uname.empty()) fileUsers.insert(uname);
        }
        accFile.close();
    }

    namespace fs = std::filesystem;
    const string suffix = "_inbox.txt";

    for (const auto& entry : fs::directory_iterator(fs::current_path())) {
        if (!entry.is_regular_file()) continue;
        string filename = entry.path().filename().string();
        if (filename.size() <= suffix.size()) continue;
        if (filename.substr(filename.size() - suffix.size()) != suffix) continue;

        // We'll support two patterns:
        // 1) single-line entries with " | " separators (sendMessage)
        // 2) multi-line blocks: "From: user" then "Subject: ..." then "Content: ..." then separator
        ifstream in(entry.path());
        if (!in) continue;

        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;

            // --- Case A: single-line message (contains " | " separators) ---
            if (line.find(" | ") != string::npos) {
                // find From:
                size_t f = line.find("From: ");
                if (f == string::npos) continue;

                // find the first " |" after the From: — this is the true end of sender field
                size_t firstSep = line.find(" |", f);
                string sender = (firstSep != string::npos)
                                ? trimLocal(line.substr(f + 6, firstSep - (f + 6)))
                                : trimLocal(line.substr(f + 6));

                // Subject and Content extraction: find their tags (robustly)
                size_t sTag = line.find(" | Subject: ");
                size_t cTag = line.find(" | Content: ");
                string subject = (sTag != string::npos && cTag != string::npos)
                                 ? trimLocal(line.substr(sTag + 11, cTag - (sTag + 11)))
                                 : "";
                string content = (cTag != string::npos)
                                 ? trimLocal(line.substr(cTag + 11))
                                 : "";

                string displaySender = fileUsers.count(sender) ? sender : "DELETED USER";

                // recipient is derived from filename (before _inbox.txt)
                string recipientUser = filename.substr(0, filename.size() - suffix.size());
                string displayRecipient = fileUsers.count(recipientUser) ? recipientUser : "DELETED USER";

                cout << "\nRecipient: " << displayRecipient
                     << "\nSender: " << displaySender
                     << "\nSubject: " << subject
                     << "\nContent: " << content
                     << "\n-------------------\n";

            } else {
                // --- Case B: multi-line block — we saw a line that is probably "From: ..." ---
                string senderRaw;
                if (line.rfind("From: ", 0) == 0) {
                    senderRaw = trimLocal(line.substr(6));
                    string subject, content;
                    // read next lines until blank or separator
                    streampos prevPos = in.tellg();
                    string next;
                    while (getline(in, next)) {
                        string t = trimLocal(next);
                        if (t.empty()) break;
                        if (t.rfind("Subject:", 0) == 0) {
                            subject = trimLocal(t.substr(8));
                        } else if (t.rfind("Content:", 0) == 0) {
                            content = trimLocal(t.substr(8));
                        } else if (t.find("----------------") != string::npos) {
                            break;
                        }
                        prevPos = in.tellg();
                    }

                    string displaySender = fileUsers.count(senderRaw) ? senderRaw : "DELETED USER";
                    string recipientUser = filename.substr(0, filename.size() - suffix.size());
                    string displayRecipient = fileUsers.count(recipientUser) ? recipientUser : "DELETED USER";

                    cout << "\nRecipient: " << displayRecipient
                         << "\nSender: " << displaySender
                         << "\nSubject: " << subject
                         << "\nContent: " << content
                         << "\n-------------------\n";
                }
                // otherwise ignore lines that do not match either pattern
            }
        }
        in.close();
    }

    cout << "\nPress Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}










// ================= FILTER MESSAGES =================
void AdminModule::filterMessages(map<string, pair<string,string>> &accounts) {
    int choice;
    cout << "\nFilter by:\n1. Sender\n2. Recipient\nChoice: ";
    if (!(cin >> choice)) { cin.clear(); cin.ignore(10000,'\n'); return; }
    cin.ignore(10000,'\n');

    if (choice == 1) {
        string senderFilter;
        cout << "Enter sender username: "; getline(cin, senderFilter);

        for (auto &acc : accounts) {
            string inboxFile = acc.first + "_inbox.txt";
            ifstream in(inboxFile);
            if (!in) continue;

            string line;
            while (getline(in,line)) {
                if (line.find("From: " + senderFilter + " |") != string::npos) {
                    size_t s_pos = line.find(" | Subject: ");
                    size_t c_pos = line.find(" | Content: ");
                    string subject = line.substr(s_pos + 11, c_pos - (s_pos + 11));
                    string content = line.substr(c_pos + 11);
                    cout << "\nRecipient: " << acc.first
                         << "\nSender: " << senderFilter
                         << "\nSubject: " << subject
                         << "\nContent: " << content
                         << "\n-------------------\n";
                }
            }
            in.close();
        }
    } else if (choice == 2) {
        string recipientFilter;
        cout << "Enter recipient username: "; getline(cin, recipientFilter);

        string inboxFile = recipientFilter + "_inbox.txt";
        ifstream in(inboxFile);
        if (!in) { cout << "No messages found.\n"; return; }

        string line;
        while (getline(in,line)) {
            size_t f_pos = line.find("From: ");
            size_t s_pos = line.find(" | Subject: ");
            size_t c_pos = line.find(" | Content: ");
            string sender = (f_pos != string::npos && s_pos != string::npos)
                            ? line.substr(f_pos + 6, s_pos - (f_pos + 6))
                            : "UNKNOWN";
            string subject = (s_pos != string::npos && c_pos != string::npos)
                             ? line.substr(s_pos + 11, c_pos - (s_pos + 11))
                             : "";
            string content = (c_pos != string::npos) ? line.substr(c_pos + 11) : "";

            cout << "\nRecipient: " << recipientFilter
                 << "\nSender: " << sender
                 << "\nSubject: " << subject
                 << "\nContent: " << content
                 << "\n-------------------\n";
        }
        in.close();
    } else cout << "Invalid choice.\n";

    cout << "\nPress Enter to continue...";
    cin.get();
}

// ================= DELETE MESSAGE =================
void AdminModule::deleteMessage(map<string, pair<string,string>> &accounts) {
    string recipient;
    cout << "Enter recipient username: ";
    cin >> recipient; cin.ignore();

    string inboxFile = recipient + "_inbox.txt";
    ifstream in(inboxFile);
    if (!in) { cout << "Recipient not found or no inbox.\n"; return; }

    vector<string> messages;
    string line;
    while (getline(in,line)) messages.push_back(line);
    in.close();

    if (messages.empty()) { cout << "No messages to delete.\n"; return; }

    cout << "\nMessages:\n";
    for (size_t i=0;i<messages.size();i++)
        cout << i+1 << ". " << messages[i] << endl;

    int del;
    cout << "Select message number to delete: ";
    if (!(cin >> del)) { cin.clear(); cin.ignore(10000,'\n'); return; }
    cin.ignore(10000,'\n');

    if (del <= 0 || del > messages.size()) { cout << "Invalid selection.\n"; return; }

    string msgLine = messages[del-1];
    messages.erase(messages.begin() + del - 1);

    ofstream out(inboxFile);
    for (auto &m : messages) out << m << endl;
    out.close();

    size_t f_pos = msgLine.find("From: ");
    size_t f_end = msgLine.find(" |", f_pos);
    if (f_pos != string::npos && f_end != string::npos) {
        string sender = msgLine.substr(f_pos + 6, f_end - (f_pos + 6));
        if (accounts.count(sender)) {
            string sentFile = sender + "_sent.txt";
            ifstream s_in(sentFile);
            vector<string> sentLines; string sline;
            while (getline(s_in,sline)) if (sline!=msgLine) sentLines.push_back(sline);
            s_in.close();
            ofstream s_out(sentFile);
            for (auto &s : sentLines) s_out << s << endl;
            s_out.close();
        }
    }

    cout << "Message deleted successfully.\n";
}


string AdminModule::cipherPassword(const string& pass) {
    string r = pass;
    for (char& c : r) c += 3;
    return r;
}

bool AdminModule::mustChangePassword(const string& uname) {
    ifstream file("ForceChange.txt");
    string u;
    while (getline(file, u)) {
        if (u == uname)
            return true;
    }
    return false;
}
void AdminModule::clearForceChange(const string& username) {
    ifstream in("ForceChange.txt");
    ofstream out("TempForce.txt");

    string line;
    while (getline(in, line)) {
        if (line != username)
            out << line << endl;
    }
    in.close();
    out.close();

    remove("ForceChange.txt");
    rename("TempForce.txt", "ForceChange.txt");
}
void AdminModule::forcePasswordChange(const string& userN) {
    system("cls");

    string newpass, repass;

    cout << "---------- PASSWORD RESET REQUIRED ----------\n\n";

    do {
        cout << "Enter new password: ";
        getline(cin, newpass);
        while (!isValidPassword(newpass)) {
            cout << "\nPassword must be at least 8 chars with uppercase, lowercase, digit, and special char. Returning to main menu...\n";
            cout << "\nEnter new password: ";
            getline(cin, newpass);
            if (isValidPassword(newpass)) {
                cout << "Re-enter password: ";
                getline(cin, repass);

                if (newpass != repass || newpass.empty())
                    cout << "Passwords do not match. Try again.\n\n";
                break;

            }
        }


    } while (newpass != repass || newpass.empty() );

    ifstream in("AccCreated.txt");
    ofstream out("temp.txt");

    string line;
    while (getline(in, line)) {
        size_t p1 = line.find('|');
        size_t p2 = line.find('|', p1 + 1);
        size_t p3 = line.find('|', p2 + 1);

        if (p1 == string::npos || p2 == string::npos || p3 == string::npos) {
            out << line << endl;
            continue;
        }

        string username = line.substr(0, p1);

        if (username == userN) {
            out << line.substr(0, p2 + 1)
                << newpass
                << line.substr(p3) << endl;
        } else {
            out << line << endl;
        }
    }

    in.close();
    out.close();
    remove("AccCreated.txt");
    rename("temp.txt", "AccCreated.txt");
    clearForceChange(userN);
    cout << "\nPassword updated successfully.\n";
    cout << "Please log in again.\n";
    system("pause");
}

bool AdminModule::isLocked(const string& user) {
    ifstream in("locked_accounts.txt");
    string x;
    while (in >> x) if (x==user) return true;
    return false;
}

// -------- UNLOCK LOCKED USER ACCOUNTS --------
void AdminModule::unlockUserAccount() {
    ifstream lockFile("locked_accounts.txt");
    if (!lockFile) { cout << "\nNo locked accounts found.\n"; return; }

    vector<string> lockedUsers;
    string username;
    while (lockFile >> username) lockedUsers.push_back(username);
    lockFile.close();

    if (lockedUsers.empty()) { cout << "\nNo locked accounts.\n"; return; }

    cout << "===== LOCKED ACCOUNTS =====\n";
    for (size_t i=0;i<lockedUsers.size();i++) cout << i+1 << ". " << lockedUsers[i] << endl;

    cout << "\nSelect a user to unlock (0 to cancel): ";
    int choice; cin >> choice;
    if (choice<=0 || choice>lockedUsers.size()) { cout << "\nCancelled.\n"; return; }

    string selectedUser = lockedUsers[choice-1];
    cout << "\nUnlock account " << selectedUser << "? (Y/N): ";
    char confirm; cin >> confirm;

    if (confirm=='Y'||confirm=='y') {
        ofstream tempFile("temp_lock.txt");
        for (size_t i=0;i<lockedUsers.size();i++)
            if (i!=(size_t)(choice-1)) tempFile << lockedUsers[i] << endl;
        tempFile.close();
        remove("locked_accounts.txt");
        rename("temp_lock.txt","locked_accounts.txt");
        cout << "\nAccount " << selectedUser << " unlocked successfully.\n";
    } else cout << "\nAccount remains locked.\n";
}

string AdminModule::loadAdminPassword() {
    ifstream in(adminPasswordFile);
    string pass;
    if (in) { getline(in,pass); in.close(); }
    else { pass="051905"; saveAdminPassword(pass); }
    return pass;
}

void AdminModule::saveAdminPassword(const string& newPass) {
    ofstream out(adminPasswordFile);
    out << newPass;
    out.close();
}
bool AdminModule::isValidPassword(const string &pw) {
    if(pw.length() < 8) return false;
    bool hasUpper=false, hasLower=false, hasDigit=false, hasSpecial=false;
    for(char c: pw) {
        if(isupper(c)) hasUpper=true;
        else if(islower(c)) hasLower=true;
        else if(isdigit(c)) hasDigit=true;
        else hasSpecial=true;
    }
    return hasUpper && hasLower && hasDigit && hasSpecial;
}

void AdminModule::changeAdminPassword() {
    string oldp,newp,conf;
    cout << "Enter old password: ";
    cin >> oldp;
    string currentPass = loadAdminPassword();
    if (oldp!=currentPass) { cout << "Incorrect old password.\n"; return; }

    cout << "Enter new password: ";
    cin >> newp;
    cout << "Confirm new password: ";
    cin >> conf;

    if (newp==conf) { saveAdminPassword(newp); cout << "Admin password changed successfully.\n"; }
    else cout << "Passwords do not match.\n";
}
string AdminModule ::RandomSecurityQuestion(const map<string, string>& quiz) {
    vector<string> keys;
    for (auto& q : quiz) keys.push_back(q.first);  // store all question strings
    srand(time(0));
    int randomIndex = rand() % keys.size();
    return keys[randomIndex]; // return a random question
}
void AdminModule ::loadQuestions(map<string, string>& quiz) {
    quiz["What is 1+1"] = "2";
    quiz["What is 5 + 7?"] = "12";
    quiz["what is square root of 16'?"] = "4";
    quiz["What is 1 + 1 in binary digits"] = "10";
    quiz["What is 10+10 in binary digits ?"] = "100";
    quiz["What is 11x11?"] = "121";
    quiz["What is 6x7?"] = "42";
    quiz["How many continents are there?"] = "7";
    quiz["How many CAPS letters in this word (CpE) "] = "2";
    quiz["What is the square root of 64?"] = "8";
}
void AdminModule::replaceDeletedUserInMessages(
    const string& deletedUser,
    map<string, pair<string,string>>& accounts
) {
    for (auto& acc : accounts) {
        string uname = acc.first;

        // -------- INBOX --------
        {
            string inboxFile = uname + "_inbox.txt";
            ifstream in(inboxFile);
            if (in) {
                vector<string> lines;
                string line;

                while (getline(in, line)) {
                    string target = "From: " + deletedUser + " |";
                    size_t pos = line.find(target);
                    if (pos != string::npos) {
                        line.replace(pos, target.length(),
                                     "From: DELETED USER |");
                    }
                    lines.push_back(line);
                }
                in.close();

                ofstream out(inboxFile);
                for (auto& l : lines) out << l << endl;
                out.close();
            }
        }

        {
            string sentFile = uname + "_sent.txt";
            ifstream in(sentFile);
            if (in) {
                vector<string> lines;
                string line;
                while (getline(in, line)) {
                    string target = "From: " + deletedUser + " |";
                    size_t pos = line.find(target);
                    if (pos != string::npos) {
                        line.replace(pos, target.length(),
                                     "From: DELETED USER |");
                    }
                    lines.push_back(line);
                }
                in.close();
                ofstream out(sentFile);
                for (auto& l : lines) out << l << endl;
                out.close();
            }
        }
    }
}
string AdminModule :: trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    size_t end   = s.find_last_not_of(" \t\r\n");
    if (start == string::npos) return "";
    return s.substr(start, end - start + 1);
}


