#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <string>
#include <ctime>
#include <limits>
#include <filesystem>
using namespace std;

const string DIR = "data/";
const string MEMBERS = DIR + "members.txt";
const string PAYMENTS = DIR + "payments.txt";
const string PLANS = DIR + "membership_plans.txt";

string today();
int readInt(const string& prompt, int low, int high);
string readText(const string& prompt);
void displayPlans();

// Abstract base class: demonstrates abstraction.
class Person {
protected:
    string name, phone;
public:
    Person(string n = "", string p = "") : name(n), phone(p) {}
    virtual void display() const = 0;
    virtual ~Person() {}
};

// Member inherits Person: demonstrates inheritance.
class Member : public Person {
private: // Encapsulation: member data is kept private.
    int id, duration;
    string plan, joinDate;
    double fee;
public:
    Member(int i = 0, string n = "", string p = "", string pl = "",
           double f = 0, int d = 0, string jd = "")
        : Person(n, p), id(i), duration(d), plan(pl), joinDate(jd), fee(f) {}

    int getId() const { return id; }
    string getName() const { return name; }
    double getFee() const { return fee; }
    string getJoinDate() const { return joinDate; }
    int getDuration() const { return duration; }

    void setDetails(string n, string p) { name = n; phone = p; }

    void display() const override {
        cout << left << setw(7) << id << setw(20) << name
             << setw(15) << phone << setw(13) << plan
             << setw(11) << fixed << setprecision(2) << fee
             << setw(13) << joinDate << expiryDate() << '\n';
    }

    string expiryDate() const {
        tm t = {};
        stringstream ss(joinDate);
        ss >> get_time(&t, "%d-%m-%Y");
        if (ss.fail()) return "Invalid date";
        t.tm_mday += duration;
        mktime(&t);
        stringstream out;
        out << put_time(&t, "%d-%m-%Y");
        return out.str();
    }

    string toFile() const {
        stringstream ss;
        ss << id << '|' << name << '|' << phone << '|' << plan << '|'
           << fee << '|' << duration << '|' << joinDate;
        return ss.str();
    }

    static bool fromFile(const string& line, Member& m) {
        stringstream ss(line);
        string id, fee, days, n, p, pl, date;
        if (!(getline(ss,id,'|') && getline(ss,n,'|') && getline(ss,p,'|') &&
              getline(ss,pl,'|') && getline(ss,fee,'|') &&
              getline(ss,days,'|') && getline(ss,date))) return false;
        try {
            m = Member(stoi(id), n, p, pl, stod(fee), stoi(days), date);
            return true;
        } catch (...) { return false; }
    }
};

class Payment {
public:
    static void record(const Member& m, const string& note) {
        ofstream file(PAYMENTS, ios::app);
        file << m.getId() << '|' << m.getName() << '|'
             << fixed << setprecision(2) << m.getFee() << '|'
             << today() << '|' << note << '\n';
    }

    static void history() {
        ifstream file(PAYMENTS);
        string line;
        cout << "\nID     Member               Amount       Date         Description\n"
             << string(75, '-') << '\n';
        bool found = false;
        while (getline(file, line)) {
            stringstream ss(line);
            string id, name, amount, date, note;
            if (getline(ss,id,'|') && getline(ss,name,'|') &&
                getline(ss,amount,'|') && getline(ss,date,'|') &&
                getline(ss,note)) {
                cout << left << setw(7) << id << setw(21) << name
                     << setw(13) << amount << setw(13) << date << note << '\n';
                found = true;
            }
        }
        if (!found) cout << "No payment records found.\n";
    }

    static double totalRevenue() {
        ifstream file(PAYMENTS);
        string line;
        double total = 0;
        while (getline(file, line)) {
            stringstream ss(line);
            string id, name, amount;
            if (getline(ss,id,'|') && getline(ss,name,'|') && getline(ss,amount,'|')) {
                try { total += stod(amount); } catch (...) {}
            }
        }
        return total;
    }
};

class Gym {
private:
    vector<Member> members;

    void loadMembers() {
        members.clear();
        ifstream file(MEMBERS);
        string line;
        Member m;
        while (getline(file, line))
            if (Member::fromFile(line, m)) members.push_back(m);
    }

    void saveMembers() const {
        ofstream file(MEMBERS);
        for (const auto& m : members) file << m.toFile() << '\n';
    }

    int nextId() const {
        int id = 1001;
        for (const auto& m : members) id = max(id, m.getId() + 1);
        return id;
    }

    Member* findMember(int id) {
        for (auto& m : members)
            if (m.getId() == id) return &m;
        return nullptr;
    }

public:
    Gym() { loadMembers(); }

    void registerMember() {
        cout << "\n--- New Member Registration ---\n";
        string n = readText("Full name: ");
        string p = readText("Phone number: ");
        displayPlans();
        int choice = readInt("Choose plan (1-3): ", 1, 3);

        string plan;
        int days = 0;
        double fee = 0;
        ifstream file(PLANS);
        string line;
        for (int i = 1; i <= choice && getline(file, line); ++i) {
            if (i == choice) {
                string d, f;
                stringstream ss(line);
                getline(ss, plan, '|');
                getline(ss, d, '|');
                getline(ss, f);
                days = stoi(d);
                fee = stod(f);
            }
        }

        Member m(nextId(), n, p, plan, fee, days, today());
        members.push_back(m);
        saveMembers();
        Payment::record(m, "Membership registration");
        cout << "Registration successful! Member ID: " << m.getId()
             << "\nMembership expires on: " << m.expiryDate() << '\n';
    }

    void displayMembers() const {
        if (members.empty()) { cout << "No members found.\n"; return; }
        cout << left << setw(7) << "ID" << setw(20) << "Name"
             << setw(15) << "Phone" << setw(13) << "Plan"
             << setw(11) << "Fee" << setw(13) << "Joined" << "Expiry\n"
             << string(92, '-') << '\n';
        for (const auto& m : members) m.display();
    }

    void searchMember() {
        int id = readInt("Enter Member ID: ", 1, 999999999);
        Member* m = findMember(id);
        if (m) {
            cout << "\nMember found:\n";
            cout << left << setw(7) << "ID" << setw(20) << "Name"
                 << setw(15) << "Phone" << setw(13) << "Plan"
                 << setw(11) << "Fee" << setw(13) << "Joined" << "Expiry\n";
            m->display();
        } else cout << "Member not found.\n";
    }

    void updateMember() {
        int id = readInt("Enter Member ID to update: ", 1, 999999999);
        Member* m = findMember(id);
        if (!m) { cout << "Member not found.\n"; return; }
        m->setDetails(readText("New name: "), readText("New phone number: "));
        saveMembers();
        cout << "Member details updated.\n";
    }

    void deleteMember() {
        int id = readInt("Enter Member ID to delete: ", 1, 999999999);
        for (auto it = members.begin(); it != members.end(); ++it) {
            if (it->getId() == id) {
                cout << "Delete member " << it->getName() << "? (1=Yes, 0=No): ";
                int confirm = readInt("", 0, 1);
                if (confirm) {
                    members.erase(it);
                    saveMembers();
                    cout << "Member deleted. Payment history is retained.\n";
                } else cout << "Deletion cancelled.\n";
                return;
            }
        }
        cout << "Member not found.\n";
    }

    void dashboard() const {
        cout << "\n========== GYM DASHBOARD ==========\n"
             << "Total registered members : " << members.size() << '\n'
             << "Total recorded revenue   : Rs. "
             << fixed << setprecision(2) << Payment::totalRevenue() << '\n'
             << "===================================\n";
    }
};

string today() {
    time_t now = time(nullptr);
    tm *t = localtime(&now);
    stringstream ss;
    ss << put_time(t, "%d-%m-%Y");
    return ss.str();
}

int readInt(const string& prompt, int low, int high) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= low && value <= high) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cout << "Invalid input. Try again.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string readText(const string& prompt) {
    string value;
    do {
        cout << prompt;
        getline(cin, value);
        if (value.empty() || value.find('|') != string::npos)
            cout << "Input cannot be empty or contain '|'.\n";
    } while (value.empty() || value.find('|') != string::npos);
    return value;
}

void displayPlans() {
    ifstream file(PLANS);
    string line;
    cout << "\nAvailable Membership Plans\n"
         << "Plan                 Duration(days)    Fee\n"
         << string(45, '-') << '\n';
    while (getline(file, line)) {
        stringstream ss(line);
        string name, days, fee;
        if (getline(ss,name,'|') && getline(ss,days,'|') && getline(ss,fee))
            cout << left << setw(21) << name << setw(19) << days << fee << '\n';
    }
}

int main() {
    filesystem::create_directories(DIR);
    ifstream check(PLANS);
    if (!check.good()) {
        ofstream plans(PLANS);
        plans << "Monthly|30|1000\nQuarterly|90|2500\nYearly|365|8000\n";
    }
    ofstream(MEMBERS, ios::app).close();
    ofstream(PAYMENTS, ios::app).close();

    Gym gym;
    int choice;
    do {
        cout << "\n========== GYM MANAGEMENT SYSTEM ==========\n"
             << "1. Register New Member\n"
             << "2. Display All Members\n"
             << "3. Search Member\n"
             << "4. Update Member Details\n"
             << "5. Delete Member\n"
             << "6. Display Membership Plans\n"
             << "7. View Payment History\n"
             << "8. Dashboard\n"
             << "0. Exit\n"
             << "===========================================\n";
        choice = readInt("Enter your choice: ", 0, 8);
        switch (choice) {
            case 1: gym.registerMember(); break;
            case 2: gym.displayMembers(); break;
            case 3: gym.searchMember(); break;
            case 4: gym.updateMember(); break;
            case 5: gym.deleteMember(); break;
            case 6: displayPlans(); break;
            case 7: Payment::history(); break;
            case 8: gym.dashboard(); break;
            case 0: cout << "Thank you for using Gym Management System!\n"; break;
        }
    } while (choice != 0);
    return 0;
}
