#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <iomanip>
#include <cstdlib>
#include <ctime>
using namespace std;

struct Reading { int id; int hour; double temp, vib, pres; };
struct Machine {
    int id;
    double avgTemp, avgVib, avgPres;
    double tTrend, vTrend, pTrend;
    double hoursToFailure;   // -1 means safe
    int health;
    string status;
};

const double TEMP_WARN = 80, TEMP_DANGER = 95;
const double VIB_WARN = 6,   VIB_DANGER = 10;
const double PRES_WARN = 7,  PRES_DANGER = 9;
const int WINDOW = 5;

vector<Reading> readings;
vector<Machine> machines;

double noise() { return (rand() % 100) / 100.0 - 0.5; }

void generateSampleData() {
    ofstream f("sensors.txt");
    for (int h = 0; h < 48; h++) {
        f << 1 << "," << h << "," << 65 + noise() << "," << 3 + noise() << "," << 5 + noise() << "\n";
        f << 2 << "," << h << "," << 70 + 0.5 * h + noise() << "," << 4 + 0.05 * h + noise() << "," << 6 + noise() << "\n";
        f << 3 << "," << h << "," << 72 + noise() << "," << 3 + 0.12 * h + noise() << "," << 5 + 0.03 * h + noise() << "\n";
    }
    f.close();
    cout << "Sample data created in sensors.txt. Now run option 2 to load it.\n";
}

bool loadData() {
    ifstream f("sensors.txt");
    if (!f) { cout << "File not found. Run option 1 first.\n"; return false; }
    readings.clear();
    string line;
    int bad = 0;
    while (getline(f, line)) {
        stringstream ss(line);
        string t[5];
        int n = 0;
        while (n < 5 && getline(ss, t[n], ',')) n++;
        if (n != 5) { bad++; continue; }
        try {
            Reading r{stoi(t[0]), stoi(t[1]), stod(t[2]), stod(t[3]), stod(t[4])};
            readings.push_back(r);
        } catch (...) { bad++; }
    }
    cout << readings.size() << " readings loaded, " << bad << " invalid lines skipped.\n";
    return !readings.empty();
}

// hours until value reaches danger; -1 if not rising
double predictHours(double avg, double trend, double danger) {
    if (avg >= danger) return 0;
    if (trend <= 0) return -1;
    return (danger - avg) / trend;
}

int penalty(double avg, double warn, double danger) {
    if (avg > danger) return 40;
    if (avg > warn) return 20;
    return 0;
}

string getStatus(int h) {
    if (h >= 70) return "HEALTHY";
    if (h >= 40) return "WARNING";
    return "CRITICAL";
}

void analyze() {
    machines.clear();
    map<int, vector<Reading>> groups;
    for (auto &r : readings) groups[r.id].push_back(r);

    for (auto &g : groups) {
        vector<Reading> &v = g.second;
        int n = min((int)v.size(), WINDOW);
        int start = v.size() - n;
        Machine m{};
        m.id = g.first;
        for (int i = start; i < (int)v.size(); i++) {
            m.avgTemp += v[i].temp; m.avgVib += v[i].vib; m.avgPres += v[i].pres;
        }
        m.avgTemp /= n; m.avgVib /= n; m.avgPres /= n;

        Reading &a = v[start], &b = v.back();
        double dh = b.hour - a.hour;
        if (dh > 0) {
            m.tTrend = (b.temp - a.temp) / dh;
            m.vTrend = (b.vib - a.vib) / dh;
            m.pTrend = (b.pres - a.pres) / dh;
        }

        double h1 = predictHours(m.avgTemp, m.tTrend, TEMP_DANGER);
        double h2 = predictHours(m.avgVib, m.vTrend, VIB_DANGER);
        double h3 = predictHours(m.avgPres, m.pTrend, PRES_DANGER);
        m.hoursToFailure = -1;
        for (double h : {h1, h2, h3})
            if (h >= 0 && (m.hoursToFailure < 0 || h < m.hoursToFailure)) m.hoursToFailure = h;

        int score = 100;
        score -= penalty(m.avgTemp, TEMP_WARN, TEMP_DANGER);
        score -= penalty(m.avgVib, VIB_WARN, VIB_DANGER);
        score -= penalty(m.avgPres, PRES_WARN, PRES_DANGER);
        if (m.hoursToFailure >= 0 && m.hoursToFailure < 24) score -= 15;
        m.health = max(0, min(100, score));
        m.status = getStatus(m.health);
        machines.push_back(m);
    }
    sort(machines.begin(), machines.end(),
         [](const Machine &x, const Machine &y) { return x.health < y.health; });
}

string failText(const Machine &m) {
    if (m.hoursToFailure < 0) return "safe";
    stringstream ss;
    ss << fixed << setprecision(1) << m.hoursToFailure << " hrs";
    return ss.str();
}

void printHeader(ostream &o) {
    o << left << setw(9) << "Machine" << setw(8) << "Health" << setw(10) << "Status"
      << setw(9) << "Temp" << setw(9) << "Vib" << setw(9) << "Pres" << "Time to failure\n";
    o << string(65, '-') << "\n";
}

void printRow(ostream &o, const Machine &m) {
    o << left << "M" << setw(8) << m.id << setw(8) << m.health << setw(10) << m.status
      << fixed << setprecision(1) << setw(9) << m.avgTemp << setw(9) << m.avgVib
      << setw(9) << m.avgPres << failText(m) << "\n";
}

// writes alerts to any output stream (screen or file); returns true if any alert existed
bool printAlerts(ostream &o) {
    bool any = false;
    for (auto &m : machines)
        if (m.status != "HEALTHY") {
            any = true;
            o << "ALERT: Machine M" << m.id << " is " << m.status
              << " (health " << m.health << "), time to failure: " << failText(m) << "\n";
        }
    if (!any) o << "All machines are healthy.\n";
    return any;
}

void showDashboard() {
    if (machines.empty()) { cout << "Load data first (option 2).\n"; return; }
    printHeader(cout);
    for (auto &m : machines) printRow(cout, m);
}

void showAlerts() {
    if (machines.empty()) { cout << "Load data first (option 2).\n"; return; }
    printAlerts(cout);
}

void saveReport() {
    if (machines.empty()) { cout << "Load data first (option 2).\n"; return; }
    ofstream f("report.txt");
    f << "FactoryPulse Maintenance Report\n\n";
    printHeader(f);
    for (auto &m : machines) printRow(f, m);
    f << "\nAlerts\n" << string(65, '-') << "\n";
    printAlerts(f);
    f << "\nPriority: fix M" << machines[0].id << " first.\n";
    cout << "Report saved to report.txt.\n";
}

int main() {
    srand(time(0));
    int choice;
    do {
        cout << "\n===== FactoryPulse =====\n"
             << "1. Generate sample data\n2. Load sensor data\n3. Machine dashboard\n"
             << "4. View alerts\n5. Save maintenance report\n6. Exit\nChoice: ";
        if (!(cin >> choice)) { cin.clear(); cin.ignore(1000, '\n'); choice = 0; }
        switch (choice) {
            case 1: generateSampleData(); break;
            case 2: if (loadData()) analyze(); break;
            case 3: showDashboard(); break;
            case 4: showAlerts(); break;
            case 5: saveReport(); break;
            case 6: cout << "Goodbye!\n"; break;
            default: cout << "Invalid option.\n";
        }
    } while (choice != 6);
    return 0;
}
