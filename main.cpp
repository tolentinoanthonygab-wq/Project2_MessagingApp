// main.cpp
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <mmsystem.h>
#include <shellapi.h>
#pragma comment(lib, "winmm.lib")

#ifdef byte
#undef byte
#endif

#include <filesystem>
#include <iostream>
#include <fstream>
#include <map>
#include <set>
#include <ctime>
#include <cstdlib>
#include <string>
#include <vector>
#include <sstream>

#include "user.h"
#include "admin.h"

using namespace std;
namespace fs = std::filesystem;

static void printMciError(MCIERROR err) {
    if (err == 0) return;
    char buf[256] = {0};
    if (mciGetErrorStringA(err, buf, sizeof(buf)))
        cerr << "MCI Error: " << buf << " (code " << err << ")\n";
    else
        cerr << "MCI Error code: " << err << "\n";
}

inline bool playBackgroundMusic_debug(const std::string& path) {
    char cwd[512];
    if (GetCurrentDirectoryA(sizeof(cwd), cwd))
        cout << "Working dir: " << cwd << "\n";

    if (!fs::exists(path)) {
        cerr << "File not found: " << path << "\n";
        return false;
    }

    // close any previous alias
    mciSendStringA("stop __bgm", NULL, 0, NULL);
    mciSendStringA("close __bgm", NULL, 0, NULL);

    string cmd = "open \"" + path + "\" type mpegvideo alias __bgm";
    MCIERROR err = mciSendStringA(cmd.c_str(), NULL, 0, NULL);
    if (err != 0) {
        printMciError(err);
        // try without type
        cmd = "open \"" + path + "\" alias __bgm";
        err = mciSendStringA(cmd.c_str(), NULL, 0, NULL);
        if (err != 0) {
            printMciError(err);
        }
    }

    if (err == 0) {
        err = mciSendStringA("play __bgm repeat", NULL, 0, NULL);
        if (err != 0) {
            printMciError(err);
            mciSendStringA("close __bgm", NULL, 0, NULL);
            return false;
        }
        cout << "MCI: Playing (alias __bgm)\n";
        return true;
    }

    // Fallback: open with default external app
    cout << "Attempting fallback: opening with default application\n";
    HINSTANCE h = ShellExecuteA(NULL, "open", path.c_str(), NULL, NULL, SW_SHOW);
    if ((intptr_t)h <= 32) {
        cerr << "ShellExecute failed (code " << (intptr_t)h << ")\n";
        return false;
    }
    cout << "Fallback: launched external player\n";
    return true;
}

// Try to resolve a user-specified path by checking common candidate locations.
// If found, returns the resolved absolute path; otherwise returns empty string.
static string resolveMusicPath(const string& requested) {
    // If requested is empty -> fail fast
    if (requested.empty()) return "";

    // If requested already exists as-is (absolute or relative to cwd), use it
    fs::path pReq = requested;
    if (pReq.is_relative()) {
        // try as given (relative to cwd)
        if (fs::exists(pReq)) return fs::absolute(pReq).string();
    } else {
        if (fs::exists(pReq)) return fs::absolute(pReq).string();
    }

    // Extract filename
    fs::path filename = pReq.filename();
    if (filename.empty()) return "";

    // Get current working directory
    fs::path cwd = fs::current_path();

    // Build candidate directories to search: cwd, cwd/music, parent(cwd), parent(cwd)/music, grandparent/music
    vector<fs::path> candDirs;
    candDirs.push_back(cwd);
    candDirs.push_back(cwd / "music");
    if (cwd.has_parent_path()) {
        candDirs.push_back(cwd.parent_path());
        candDirs.push_back(cwd.parent_path() / "music");
        if (cwd.parent_path().has_parent_path()) {
            candDirs.push_back(cwd.parent_path().parent_path() / "music");
        }
    }

    // Also try project-relative pattern: cwd / "cmake-build-debug" / "music" (in case you run from project root)
    candDirs.push_back(cwd / "cmake-build-debug" / "music");

    // Try each candidate
    for (const auto& d : candDirs) {
        fs::path tryPath = d / filename;
        if (fs::exists(tryPath)) {
            return fs::absolute(tryPath).string();
        }
    }

    // As a last resort, try to search upward up to 3 levels for a "music" folder and filename
    fs::path probe = cwd;
    for (int i = 0; i < 3; ++i) {
        if (fs::exists(probe / "music" / filename)) {
            return fs::absolute(probe / "music" / filename).string();
        }
        if (!probe.has_parent_path()) break;
        probe = probe.parent_path();
    }

    return ""; // not found
}

inline void playBackgroundMusic_silent(const std::string& path) {
    playBackgroundMusic_debug(path);
}

class project2 {
private:
    map<string, pair<string,string>> accounts;
    UserModule userModule;
    AdminModule adminModule;

public:
    project2() { srand((unsigned)time(nullptr)); loadAccounts(); }

    void run() {
        User u;
        int choice;

        while (true) {
            display();
            cout << "Enter Choice: ";

            if (!(cin >> choice)) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "\nInvalid input. Please enter a number.\n";
                continue;
            }

            cin.ignore(10000, '\n');

            switch (choice) {
                case 1: userModule.userLogin(u, accounts); break;
                case 2: adminModule.adminLogin(accounts); break;
                case 3: createAccount(); break;
                case 4: adminModule.ForgotPassword(); break;
                case 5:
                    cout << "\n\t\tExiting program....\n\n";
                    return;
                default:
                    cout << "\nInvalid choice. Please select 1–5.\n";
                    break;
            }
        }
    }

private:
    void loadAccounts() {
        ifstream file("AccCreated.txt");
        if(!file) return;
        string line;
        while(getline(file, line)) {
            if(line.empty()) continue;
            while (getline(file, line)) {
                if (line.empty()) continue;
                vector<string> parts;
                string token;
                stringstream ss(line);
                while (getline(ss, token, '|')) {
                    if (!token.empty()) parts.push_back(token);
                }
                if (parts.size() < 4) continue;
                string username = parts[0];
                string password = parts[2];
                string sec      = parts[3];
                accounts[username] = {password, sec};
            }
        }
        file.close();
    }

    void display() {
        cout << "\n\n-----------------------------\n";
        cout << "   WELCOME TO PROJECT 2\n";
        cout << "-----------------------------\n\n";
        cout << "1. USER LOG-IN\n";
        cout << "2. ADMIN LOG-IN\n";
        cout << "3. Create Account\n";
        cout << "4. Forgot Password\n";
        cout << "5. EXIT\n\n";
    }

    string securityQuestion() {
        string q[] = {"What color is the sky?","Are you a robot?","What is your favorite color?",
                      "What is the hardest department in JRMSU?","Are you human?"};
        return q[rand()%5];
    }

    bool isValidPassword(const string &pw) {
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

    void createAccount() {
        cout << "\n\t\t\t\tCREATE ACCOUNT\n\n";
        string name, username, password, repass, secAnswer;
        cin.ignore();
        cout << "Name: ";
        getline(cin, name);
        set<string> existingUsers;
        for(auto &p : accounts) existingUsers.insert(p.first);
        cout << "Username: ";
        cin >> username;
        if(existingUsers.count(username)) {
            cout << "\nUsername already exists. Returning to main menu...\n";
            return;
        }
        cout << "Password: "; cin >> password;
        cout << "Re-enter Password: "; cin >> repass;
        if(password != repass) {
            cout << "\nPasswords do not match. Returning to main menu...\n";
            return;
        }
        if(!isValidPassword(password)) {
            cout << "\nPassword must be at least 8 chars with uppercase, lowercase, digit, and special char. Returning to main menu...\n";
            return;
        }
        cin.ignore();
        string question = securityQuestion();
        cout << "\nSecurity Question:\n" << question << endl;
        cout << "Answer: "; getline(cin, secAnswer);
        accounts[username] = {password, secAnswer};
        ofstream accFile("AccCreated.txt", ios::app);
        string description = "DEFAULT USER";
        accFile << username << "|"
                << name << "|"
                << password << "|"
                << secAnswer << "|"
                << description << "|"
                << endl;
        accFile.close();
        ofstream userFile("Username.txt", ios::app);
        userFile << username << endl;
        userFile.close();
        ofstream profileFile("profile_" + username + ".txt");
        profileFile << name << endl << "DEFAULT USER" << endl;
        profileFile.close();
        cout << "\nAccount created successfully. Returning to main menu...\n";
    }

};

int main(){

    project2 app;

    // Put here the path you originally intended. For testing you can set an absolute path.
    // Example absolute (recommended for testing):
    const string REQUESTED = "C:\\Users\\aotre\\Downloads\\ssss\\cmake-build-debug\\music\\Precious_Stars_in_the_Sky_KLICKAUD.mp3";
   // Example relative the common case (when MP3 placed in build/music):
   // const string REQUESTED = "music/Precious_Stars_in_the_Sky_KLICKAUD.mp3";
   // const string REQUESTED = "music/Precious_Stars_in_the_Sky_KLICKAUD.mp3";

    string resolved = resolveMusicPath(REQUESTED);
    if (resolved.empty()) {
        cerr << "Could not find the music file using common locations. Tried: '" << REQUESTED << "'\n";
        cerr << "Put the MP3 in one of:\n";
        cerr << "  - current working dir\n  - current_working_dir/music\n  - parent_of_cwd/music\n  - project_root/music\n";
        cout << "Proceeding without background music.\n";
    } else {
        cout << "Resolved music path: " << resolved << "\n";
        bool ok = playBackgroundMusic_debug(resolved);
        cout << "playBackgroundMusic returned: " << (ok ? "OK" : "FAIL") << "\n";
    }

    // Run the app (music will continue while the app runs if playback succeeded)
    app.run();

    return 0;
}
