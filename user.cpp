#include "user.h"
#include "admin.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <set>
#include <algorithm>
#include<limits>
using namespace std;

// -------- USER LOGIN --------
void UserModule::userLogin(User &u, map<string, pair<string,string>>& accounts) {
    string username, pass;
    int attempts = 0;
    const int MAX_ATTEMPTS = 5;
    const string DEFAULT_PASSWORD = "H@ppy4e@r";

    AdminModule admin;

    while (true) {
        cout << "\n\t\t\t\tUSER LOGIN\n\n";
        cout << "Username: ";
        cin >> username;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        // Check if account exists
        if (!accounts.count(username)) {
            cout << "Invalid username. Try again.\n";
            continue;
        }

        // Check if account is locked
        ifstream lockFile("locked_accounts.txt");
        string line;
        bool isLocked = false;
        while (getline(lockFile, line)) {
            if (line == username) {
                isLocked = true;
                break;
            }
        }
        lockFile.close();

        if (isLocked) {
            cout << "This account is locked. Contact admin to unlock.\n";
            char contact;
            cout << "Do you want to request admin to unlock your account? (Y/N): ";
            cin >> contact; cin.ignore();

            if (contact == 'Y' || contact == 'y') {
                ofstream req("locked_accounts.txt", ios::app);
                req << username << endl;
                req.close();
                cout << "Admin has been notified. Please wait for unlock.\n";
            }
            return;
        }

        // Check if password reset requested by admin
        ifstream forceFile("ForceChange.txt");
        bool resetRequested = false;
        while (getline(forceFile, line)) {
            if (line == username) {
                resetRequested = true;
                break;
            }
        }
        forceFile.close();

        // If reset requested, pre-fill default password
        if (resetRequested) {
            pass = DEFAULT_PASSWORD;
            cout << "Password: " << DEFAULT_PASSWORD << " (default password)\n";
        } else {
            cout << "Password: ";
            cin >> pass;
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }

        // Check credentials
        if ((resetRequested && pass == DEFAULT_PASSWORD) || accounts[username].first == pass) {
            u.currentUser = username;

            if (resetRequested) {
                cout << "\nYour password is the default password.\n";
                cout << "You must change it now.\n\n";
                admin.forcePasswordChange(username);
                return;
            }

            cout << "\nLogin successful!\n";
            runUserModule(u, accounts);
            return;
        } else {
            cout << "Invalid password.\n";
            attempts++;

            if (attempts >= 3 && attempts < MAX_ATTEMPTS) {
                char r;
                cout << "Do you want to request a password reset? (Y/N): ";
                cin >> r; cin.ignore();
                if (r == 'Y' || r == 'y') {
                    ofstream req("PasswordResetRequests.txt", ios::app);
                    req << username << endl;
                    req.close();
                    admin.ForgotPassword();
                    return;
                }
            }

            if (attempts >= MAX_ATTEMPTS) {

                ofstream lockOut("locked_accounts.txt", ios::app);
                lockOut << username << endl;
                lockOut.close();
                cout << "Too many failed attempts. Account locked. Contact admin to unlock.\n";
                return;
            }
        }
    }
}

// -------- RUN USER MODULE --------
void UserModule::runUserModule(User &u, map<string,pair<string,string>>& accounts){
    int choice;
    cout << "\n--- User Menu ---\n";
    cout << "1. Compose Message\n2. Inbox\n3. Sent\n4. View Announcements\n";
    cout << "5. Modify Personal Contents\n6. Modify Account Security\n";
    cout << "7. Modify Personal Connections\n8. Browse Users\n9. Log Out\n";
    cout << "Choice: ";
    cin >> choice;
    cin.ignore();

    switch(choice){
        case 1: composeMessage(u, accounts); break;
        case 2: inbox(u, accounts); break;
        case 3: sent(u, accounts); break;
        case 4: viewAnnouncements(u, accounts); break;
        case 5: modifyPersonalContents(u, accounts); break;
        case 6: modifyAccountSecurity(u, accounts); break;
        case 7: modifyPersonalConnections(u, accounts); break;
        case 8: browseUsers(u, accounts); break;
        case 9: cout << "\nLogging out...\n"; break;
        default: cout << "\nInvalid choice. Returning to main menu...\n"; break;
    }
}

// -------- SEND MESSAGE (Unified) --------
void UserModule::sendMessage(const string &from,
                             const vector<string> &to,
                             const string &subject,
                             const string &body,
                             const string &type)
{
    // ✅ ONLY Personal and Group messages go to inbox
    if (type != "Everyone") {
        for (const string& receiver : to) {
            ofstream inbox(receiver + "_inbox.txt", ios::app);
            inbox << "From: " << from
                  << " | To: " << receiver
                  << " | Subject: " << subject
                  << " | Content: " << body
                  << " | Type: " << type
                  << endl;
            inbox.close();
        }
    }

    // ✅ Save to sender's sent file (ALL types allowed)
    ofstream sent(from + "_sent.txt", ios::app);
    for (const string& r : to) {
        sent << "To: " << r
             << " | Subject: " << subject
             << " | Content: " << body
             << " | Type: " << type
             << endl;
    }
    sent.close();

    // ✅ Type-specific storage
    if (type == "Personal") {
        ofstream personal("personal_sent.txt", ios::app);
        personal << "From: " << from << " | Subject: "
                 << subject << " | Content: " << body << endl;
        personal.close();
    }
    else if (type == "Group") {
        ofstream group("group_sent.txt", ios::app);
        group << "From: " << from << " | Subject: "
              << subject << " | Content: " << body << endl;
        group.close();
    }
    else if (type == "Everyone") {
        // ✅ ONLY announcements.txt
        ofstream ann("announcements.txt", ios::app);
        ann << "Announcement by: " << from
            << " | Subject: " << subject
            << " | Content: " << body << endl;
        ann.close();
    }
}


// -------- COMPOSE MESSAGE --------
void UserModule::composeMessage(User& u, map<string,pair<string,string>>& accounts){
    string type, subject, body;
    vector<string> receivers;

    cin.ignore();
    cout << "Message Type (Personal / Group / Everyone): ";
    getline(cin,type);

    // Load all users except current
    set<string> allUsers;
    ifstream f("Username.txt");
    string tempUser;
    while(f >> tempUser) if(tempUser != u.currentUser) allUsers.insert(tempUser);
    f.close();

    if(allUsers.empty()){
        cout << "\nNo other users available to message.\n";
        runUserModule(u, accounts);
        return;
    }

    if(type=="Personal"){
        string target;
        cout << "Enter recipient username: "; getline(cin,target);
        if(allUsers.count(target)==0){ cout<<"\nUser does not exist.\n"; runUserModule(u, accounts); return; }
        receivers.push_back(target);
    } else if(type == "Group") {
        int n;
        cout << "Number of recipients: ";
        cin >> n;
        cin.ignore();

        int count = 0;
        while(count < n) {
            string target;
            cout << "Recipient " << count + 1 << ": ";
            getline(cin, target);

            if(allUsers.count(target) == 0) {
                cout << "User does not exist. Please try again.\n";
                continue; // ask again for the SAME recipient number
            }

            // Prevent duplicate recipients
            if(find(receivers.begin(), receivers.end(), target) != receivers.end()) {
                cout << "User already added. Please choose another.\n";
                continue;
            }

            receivers.push_back(target);
            count++; // only increment when a VALID recipient is added
        }
    }
    else if(type=="Everyone"){
        receivers.assign(allUsers.begin(), allUsers.end());
    } else { cout<<"Invalid type.\n"; runUserModule(u, accounts); return; }

    cout << "Subject: "; getline(cin,subject);
    cout << "Message: "; getline(cin,body);

    sendMessage(u.currentUser, receivers, subject, body, type);

    cout << "\nMessage sent successfully!\nPress Enter to return...";
    cin.get();
    runUserModule(u, accounts);
}

// -------- INBOX --------
void UserModule::inbox(User& u, map<string,pair<string,string>>& accounts){
    string inboxFile = u.currentUser + "_inbox.txt";
    ifstream file(inboxFile);
    if(!file){ cout << "\nInbox empty.\n"; runUserModule(u, accounts); return; }

    vector<string> messages;
    string line;
    while (getline(file, line)) {
        if (line.find("Type: Everyone") != string::npos)
            continue;

        if (!line.empty())
            messages.push_back(line);
    }


    if(messages.empty()){ cout << "\nInbox empty.\n"; runUserModule(u, accounts); return; }

    cout << "=========== INBOX ===========\n\n";

    for(size_t i=0;i<messages.size();i++) cout << i+1 << ". " << messages[i] << "\n";

    cout << "\nSelect a message to reply (0 to return): ";
    int choice; cin >> choice; cin.ignore();
    if(choice<=0 || choice>messages.size()){ runUserModule(u, accounts); return; }

    string selectedMsg = messages[choice-1];

    // Extract sender and subject
    size_t fromPos = selectedMsg.find("From:");
    size_t toPos   = selectedMsg.find("| To:");
    size_t subPos  = selectedMsg.find("| Subject:");
    size_t contentPos = selectedMsg.find("| Content:");
    size_t typePos = selectedMsg.find("| Type:");

    string sender = selectedMsg.substr(fromPos+5, toPos-(fromPos+5));
    string subject = (subPos!=string::npos)? selectedMsg.substr(subPos+9, contentPos-(subPos+9)) : "No Subject";
    string type = (typePos!=string::npos)? selectedMsg.substr(typePos+6) : "Personal";

    sender.erase(remove(sender.begin(), sender.end(), ' '), sender.end());
    type.erase(remove(type.begin(), type.end(), ' '), type.end());

    cout << "\nMessage from: " << sender;
    cout << "\nSubject: " << subject;
    cout << "\nContent: " << selectedMsg.substr(contentPos+9) << "\n";

    cout << "\nDo you want to reply? (Y/N): ";
    char rep; cin >> rep; cin.ignore();
    if(rep=='Y' || rep=='y'){
        string reply;
        cout << "Enter your reply: "; getline(cin, reply);

        vector<string> replyTo;
        replyTo.push_back(sender); // reply to original sender

        // Send reply
        sendMessage(u.currentUser, replyTo, "Re: "+subject, reply, type);

        cout << "\nReply sent successfully!\n";
    }

    cout << "\nPress Enter to return to User Menu...";
    cin.get();
    runUserModule(u, accounts);
}

// -------- SENT MESSAGES --------
void UserModule::sent(User& u, map<string,pair<string,string>>& accounts){
    string filename = u.currentUser + "_sent.txt";
    ifstream file(filename);
    if(!file){ cout << "\nNo sent messages.\n"; runUserModule(u, accounts); return; }

    vector<string> messages;
    string line;
    while(getline(file,line)) if(!line.empty()) messages.push_back(line);
    file.close();

    if(messages.empty()){ cout << "\nNo sent messages.\n"; runUserModule(u, accounts); return; }

    cout << "=========== SENT MESSAGES ===========\n\n";
    for(size_t i=0;i<messages.size();i++) cout << i+1 << ". " << messages[i] << "\n";

    cout << "\nSelect a message to delete (0 to return): ";
    int choice; cin >> choice;
    if(choice<=0 || choice>messages.size()){ runUserModule(u, accounts); return; }

    cout << "Are you sure you want to delete? (Y/N): ";
    char confirm; cin >> confirm;
    if(confirm=='Y' || confirm=='y'){
        messages.erase(messages.begin()+(choice-1));
        ofstream out(filename);
        for(auto &m : messages) out << m << endl;
        out.close();
        cout << "\nDeleted successfully.\n";
    } else cout << "\nDeletion cancelled.\n";

    cout << "\nPress Enter to return...";
    cin.ignore(); cin.get();
    runUserModule(u, accounts);
}

// -------- ANNOUNCEMENTS --------
void UserModule::viewAnnouncements(User& u, map<string,pair<string,string>>& accounts){
    string fileName = "announcements.txt";
    ifstream file(fileName);
    if(!file){ cout << "\nNo announcements.\n"; runUserModule(u, accounts); return; }

    vector<string> announcements;
    string line;
    while(getline(file,line)) if(!line.empty()) announcements.push_back(line);
    file.close();

    if(announcements.empty()){ cout << "\nNo announcements.\n"; runUserModule(u, accounts); return; }

    cout << "=========== ANNOUNCEMENTS ===========\n\n";
    for(size_t i=0;i<announcements.size();i++) cout << i+1 << ". " << announcements[i] << "\n";

    cout << "\nPress Enter to return...";
    cin.get();
    runUserModule(u, accounts);
}

// -------- MODIFY PERSONAL CONTENTS --------
void UserModule::modifyPersonalContents(User& u, map<string, pair<string,string>>& accounts) {


    string password;
    cout << "Enter password to continue: ";
    cin >> password;

    // Verify password
    if (accounts.find(u.currentUser) == accounts.end() || accounts[u.currentUser].first != password) {
        cout << "\nIncorrect password.\n";
        cout << "Press Enter to return to User Menu...";
        cin.ignore();
        cin.get();
        runUserModule(u, accounts);
        return;
    }

    cin.ignore(); // clear newline
    string newName, desc;

    cout << "\nEnter new Name (leave blank to keep current name: " << u.name << "): ";
    getline(cin, newName);
    if (newName.empty()) newName = u.name; // Keep current name if blank

    cout << "Enter new Description (leave blank for DEFAULT USER): ";
    getline(cin, desc);
    if (desc.empty()) desc = "DEFAULT USER";

    // Save profile
    ofstream profile("profile_" + u.currentUser + ".txt");
    profile << newName << endl << desc << endl;
    profile.close();

    // Update user object in memory
    u.name = newName;
    u.description = desc;

    cout << "\nProfile updated successfully!\n";
    cout << "Press Enter to return to User Menu...";
    cin.get();
    runUserModule(u, accounts);
}

// -------- MODIFY ACCOUNT SECURITY --------
void UserModule::modifyAccountSecurity(User& u,
    map<string, pair<string,string>>& accounts)
{
    int choice;
    cout << "===== MODIFY ACCOUNT SECURITY =====\n";
    cout << "1. Change Password\n";
    cout << "2. Change Security Answer\n";
    cout << "0. Return\n";
    cout << "Choice: ";
    cin >> choice;
    cin.ignore();

    if (choice == 0) {
        runUserModule(u, accounts);
        return;
    }

    // ================= CHANGE PASSWORD =================
    if (choice == 1) {
        string oldPass, newPass1, newPass2;
        cout << "Enter old password: ";
        getline(cin, oldPass);

        if (!accounts.count(u.currentUser) ||
            accounts[u.currentUser].first != oldPass) {
            cout << "\nIncorrect password.\n";
            cout << "Press Enter to return...";
            cin.get();
            runUserModule(u, accounts);
            return;
        }

        cout << "Enter new password (8 characters): ";
        getline(cin, newPass1);
        cout << "Re-enter new password: ";
        getline(cin, newPass2);

        if (newPass1.length() >= 8 || newPass2.length() >= 8) {
            if (newPass1 != newPass2) {
                cout << "\nPasswords do not match.\n";
                cout << "Press Enter to return...";
                cin.get();
                runUserModule(u, accounts);
                return;
            }


            // update memory
            accounts[u.currentUser].first = newPass1;

            // update file (PIPE FORMAT)
            ifstream in("AccCreated.txt");
            ofstream out("temp.txt");

            string line;
            while (getline(in, line)) {
                if (line.empty()) continue;

                vector<string> parts;
                string token;
                stringstream ss(line);

                while (getline(ss, token, '|')) {
                    if (!token.empty())
                        parts.push_back(token);
                }

                if (parts.size() < 5) continue;

                string uname = parts[0];
                string name  = parts[1];
                string pass  = parts[2];
                string sec   = parts[3];
                string desc  = parts[4];

                if (uname == u.currentUser)
                    out << uname << "|" << name << "|" << newPass1
                        << "|" << sec << "|" << desc << "|\n";
                else
                    out << uname << "|" << name << "|" << pass
                        << "|" << sec << "|" << desc << "|\n";
            }

            in.close();
            out.close();
            remove("AccCreated.txt");
            rename("temp.txt", "AccCreated.txt");

            cout << "\nPassword updated successfully!\n";
            cout << "Press Enter to return...";
            cin.get();
            runUserModule(u, accounts);
            } else {
                cout << "Password length must must be 8 characters and above.\n";
                runUserModule(u, accounts);
        }
    }

    // ================= CHANGE SECURITY ANSWER =================
    else if (choice == 2) {
        string newSec1, newSec2;
        int attempts = 0;

        while (attempts < 5) {
            cout << "Enter new security answer: ";
            getline(cin, newSec1);
            cout << "Re-enter security answer: ";
            getline(cin, newSec2);

            if (newSec1 != newSec2) {
                cout << "Answers do not match. Try again.\n";
                attempts++;
                continue;
            }

            // update memory
            accounts[u.currentUser].second = newSec1;

            // update file (PIPE FORMAT)
            ifstream in("AccCreated.txt");
            ofstream out("temp.txt");

            string line;
            while (getline(in, line)) {
                if (line.empty()) continue;

                vector<string> parts;
                string token;
                stringstream ss(line);

                while (getline(ss, token, '|')) {
                    if (!token.empty())
                        parts.push_back(token);
                }

                if (parts.size() < 5) continue;

                string uname = parts[0];
                string name  = parts[1];
                string pass  = parts[2];
                string sec   = parts[3];
                string desc  = parts[4];

                if (uname == u.currentUser)
                    out << uname << "|" << name << "|" << pass
                        << "|" << newSec1 << "|" << desc << "|\n";
                else
                    out << uname << "|" << name << "|" << pass
                        << "|" << sec << "|" << desc << "|\n";
            }

            in.close();
            out.close();
            remove("AccCreated.txt");
            rename("temp.txt", "AccCreated.txt");

            cout << "\nSecurity answer updated successfully!\n";
            cout << "Press Enter to return...";
            cin.get();
            runUserModule(u, accounts);
            return;
        }

        cout << "\nToo many failed attempts. Account locked.\n";
        cout << "Returning to main menu...\n";
        cin.get();
        return;
    }

    else {
        cout << "\nInvalid choice.\n";
        runUserModule(u, accounts);
    }
}

// -------- MODIFY PERSONAL CONNECTIONS --------
void UserModule::modifyPersonalConnections(User& u, map<string,pair<string,string>>& accounts) {


    cout << "===== PERSONAL CONNECTIONS =====\n";
    cout << "1. Add Connection (Send Request)\n";
    cout << "2. View My Connections\n";
    cout << "3. Remove Connection\n";
    cout << "4. View Connection Requests\n";
    cout << "0. Return\n";
    cout << "Choice: ";

    int choice;
    cin >> choice;

    set<string> connections;
    set<string> requests;
    string user;

    // Load connections
    ifstream conIn("connections_" + u.currentUser + ".txt");
    while (conIn >> user) connections.insert(user);
    conIn.close();

    // Load requests
    ifstream reqIn("requests_" + u.currentUser + ".txt");
    while (reqIn >> user) requests.insert(user);
    reqIn.close();

    // ---------- ADD CONNECTION (SEND REQUEST) ----------
    if (choice == 1) {
        cout << "\nRegistered Users:\n";
        for (auto& acc : accounts)
            if (acc.first != u.currentUser)
                cout << "- " << acc.first << endl;

        cout << "\nEnter username to send request: ";
        cin >> user;

        if (user == u.currentUser || !accounts.count(user)) {
            cout << "\nInvalid user.\n";
        }
        else if (connections.count(user)) {
            cout << "\nAlready connected.\n";
        }
        else {
            // Save request to the OTHER user's request file
            ofstream out("requests_" + user + ".txt", ios::app);
            out << u.currentUser << endl;
            out.close();

            cout << "\nFriend request sent.\n";
        }
    }

    // ---------- VIEW CONNECTIONS ----------
    else if (choice == 2) {
        cout << "\nMy Connections:\n";
        if (connections.empty()) cout << "None\n";
        for (auto& x : connections)
            cout << "- " << x << endl;
    }

    // ---------- REMOVE CONNECTION ----------
    else if (choice == 3) {
        cout << "\nMy Connections:\n";
        for (auto& x : connections)
            cout << "- " << x << endl;

        cout << "\nEnter username to remove: ";
        cin >> user;

        if (connections.erase(user)) {
            // Rewrite connections file
            ofstream out("connections_" + u.currentUser + ".txt");
            for (auto& x : connections) out << x << endl;
            out.close();

            cout << "\nConnection removed.\n";
        } else {
            cout << "\nUser not found.\n";
        }
    }

    // ---------- VIEW & ACCEPT / DECLINE REQUESTS ----------
    else if (choice == 4) {
        if (requests.empty()) {
            cout << "\nNo connection requests.\n";
        } else {
            cout << "\nConnection Requests:\n";
            int i = 1;
            vector<string> reqList;

            for (auto& r : requests) {
                cout << i++ << ". " << r << endl;
                reqList.push_back(r);
            }

            cout << "\nSelect request (0 to cancel): ";
            int sel;
            cin >> sel;

            if (sel > 0 && sel <= reqList.size()) {
                string selected = reqList[sel - 1];

                cout << "Accept request from " << selected << "? (Y/N): ";
                char ch;
                cin >> ch;

                if (ch == 'Y' || ch == 'y') {
                    // Add both users to each other's connections
                    connections.insert(selected);

                    ofstream out1("connections_" + u.currentUser + ".txt", ios::app);
                    out1 << selected << endl;
                    out1.close();

                    ofstream out2("connections_" + selected + ".txt", ios::app);
                    out2 << u.currentUser << endl;
                    out2.close();

                    cout << "\nConnection accepted.\n";
                } else {
                    cout << "\nRequest declined.\n";
                }

                // Remove request
                requests.erase(selected);
                ofstream reqOut("requests_" + u.currentUser + ".txt");
                for (auto& r : requests) reqOut << r << endl;
                reqOut.close();
            }
        }
    }

    else {
        runUserModule(u, accounts);
        return;
    }

    cout << "\nPress Enter to return...";
    cin.ignore();
    cin.get();
    runUserModule(u, accounts);
}
string getNameByUsername(const string& username) {
    ifstream file("AccCreated.txt");
    string line;

    while (getline(file, line)) {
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

        if (parts[0] == username)
            return parts[1]; // name
    }

    return username; // fallback
}


// -------- BROWSE USERS --------
void UserModule::browseUsers(User& u, map<string,pair<string,string>>& accounts) {

    cout << "===== BROWSE USERS =====\n";
    cout << "1. View All Users\n";
    cout << "2. Filter by Name\n";
    cout << "0. Return\n";
    cout << "Choice: ";

    int choice;
    if (!(cin >> choice)) {
        cin.clear();
        cin.ignore(10000, '\n');
        runUserModule(u, accounts);
        return;
    }
    cin.ignore(10000, '\n');

    if (choice == 0) {
        runUserModule(u, accounts);
        return;
    }

    // pair<username, name>
    vector<pair<string,string>> users;

    for (auto& acc : accounts) {
        if (acc.first == u.currentUser) continue;

        string uname = acc.first;
        string name  = getNameByUsername(uname);

        users.push_back({uname, name});
    }

    // -------- FILTER BY NAME --------
    if (choice == 2) {
        string filter;
        cout << "Enter name filter: ";
        getline(cin, filter);

        vector<pair<string,string>> filtered;
        for (auto& p : users) {
            if (p.second.find(filter) != string::npos)
                filtered.push_back(p);
        }
        users = filtered;
    }

    if (users.empty()) {
        cout << "\nNo users found.\n";
        runUserModule(u, accounts);
        return;
    }

    // -------- DISPLAY NAMES ONLY --------
    cout << "\nUsers:\n";
    for (size_t i = 0; i < users.size(); i++) {
        cout << i + 1 << ". " << users[i].second << endl;
    }

    cout << "\nSelect user to view profile (0 to return): ";
    int sel;
    if (!(cin >> sel)) {
        cin.clear();
        cin.ignore(10000, '\n');
        runUserModule(u, accounts);
        return;
    }
    cin.ignore(10000, '\n');

    if (sel <= 0 || sel > users.size()) {
        runUserModule(u, accounts);
        return;
    }

    // -------- VIEW PROFILE --------
    string uname = users[sel - 1].first;
    string name  = users[sel - 1].second;
    string desc  = "DEFAULT USER";

    cout << "\nName: " << name;
    cout << "\nUsername: " << uname;
    cout << "\nDescription: " << desc << endl;

    cout << "\n1. Add as Connection";
    cout << "\n2. Send Private Message";
    cout << "\n0. Back\nChoice: ";

    int act;
    if (!(cin >> act)) {
        cin.clear();
        cin.ignore(10000, '\n');
        runUserModule(u, accounts);
        return;
    }
    cin.ignore(10000, '\n');

    if (act == 1) {
        ofstream out("connections_" + u.currentUser + ".txt", ios::app);
        out << uname << endl;
        out.close();
        cout << "\nConnection request sent.\n";
    }
    else if (act == 2) {
        cout << "Enter message: ";
        string msg;
        getline(cin, msg);

        ofstream inbox(uname + "_inbox.txt", ios::app);
        inbox << "From: " << u.currentUser << "\n";
        inbox << "Subject: Private Message\n";
        inbox << "Content: " << msg << "\n";
        inbox << "--------------------------\n";
        inbox.close();

        cout << "\nMessage sent.\n";
    }

    cout << "\nPress Enter to return...";
    cin.get();
    runUserModule(u, accounts);
}
