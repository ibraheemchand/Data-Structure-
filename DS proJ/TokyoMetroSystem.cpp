/*
  Tokyo Metro Passenger Navigation and Management System
  CL2001 - Data Structures Lab | Fall 2026 Project

  Features: passenger registration, dataset loading, station search,
  fastest / fewest-change routes, normal + priority ticket reservation,
  travel history browsing, crash-safe menus.

  Libraries: iostream, fstream, sstream, string, vector, stack, queue, list

  Data structures:
    - Graph       : vector<Station>, each station has an adjacency list vector<Connection>
    - vector<Line>: kept sorted by line code (insertion sort)
    - Dijkstra    : O(V^2) version with vector<bool> done
    - stack       : rebuilds the route in the correct order
    - queue       : normal reservations (first come first served)
    - sorted list : priority reservations (highest first, same priority -> FIFO)
    - list        : passengers, and travel history (move older / newer)
*/
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <stack>
#include <queue>
#include <list>
using namespace std;

// The dataset has no real travel times (all -1), so time is estimated from distance
const double RIDE_MIN_PER_KM = 2.0;    // ~30 km/h including stops
const double DEFAULT_RIDE_MIN = 2.0;   // ride with unknown distance
const double WALK_MIN = 3.0;           // walk between lines inside a station
const double GROUND_MIN = 6.0;         // walk outside (street level)
const double CHANGE_PENALTY = 1000.0;  // huge cost so "fewest changes" wins first
const double INF = 1e18;               // "not reached yet" in Dijkstra

// ============================ 1. INPUT & TEXT HELPERS ============================

// Set when input is closed (Ctrl+Z). All inputs then return "0" so every menu exits.
bool inputClosed = false;

bool isDigit(char c)  { return c >= '0' && c <= '9'; }
bool isLetter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
char toLower(char c)  { return (c >= 'A' && c <= 'Z') ? char(c - 'A' + 'a') : c; }
char toUpper(char c)  { return (c >= 'a' && c <= 'z') ? char(c - 'a' + 'A') : c; }

// Adds spaces until text has the given width (in front if alignRight)
string pad(string text, int width, bool alignRight = false)
{
    while ((int)text.size() < width)
        text = alignRight ? ' ' + text : text + ' ';
    return text;
}

// 2.25 -> "2.3"
string oneDecimal(double value)
{
    stringstream s;
    s.setf(ios::fixed);
    s.precision(1);
    s << value;
    return s.str();
}

// Safe number parsing (int or double): true only if the WHOLE text is a number
template <typename T> bool parse(const string& text, T& value)
{
    stringstream s(text);
    char extra;
    return (s >> value) && !(s >> extra);
}

string trim(const string& t)
{
    size_t a = t.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    return t.substr(a, t.find_last_not_of(" \t\r\n") - a + 1);
}

// Lower-case letters and digits only: "Omote-sando" -> "omotesando"
string simplify(const string& t)
{
    string r;
    for (char c : t)
        if (isLetter(c) || isDigit(c)) r += toLower(c);
    return r;
}

// Some editors (Excel, Notepad) save 3 invisible bytes EF BB BF (a "BOM") at the very
// start of a file. If the line starts with them, they are removed.
string removeBOM(const string& line)
{
    if (line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
        return line.substr(3);
    return line;
}

// Some English names in the dataset use letters with a line on top (o-macron in "Tozai").
// This turns them into plain English letters: o-macron -> o, u-macron -> u, ...
// Any other special byte is removed, so the program prints only plain English text.
string toPlain(const string& t)
{
    const string special[] = { "\xC4\x81", "\xC4\x80", "\xC4\x93", "\xC4\x92", "\xC4\xAB", "\xC4\xAA",
                               "\xC5\x8D", "\xC5\x8C", "\xC5\xAB", "\xC5\xAA", "\xE3\x80\x80" };
    const string plain = "aAeEiIoOuU ";       // full-width space -> normal space
    string r;
    for (size_t i = 0; i < t.size();) {
        if ((unsigned char)t[i] < 0x80) { r += t[i++]; continue; }
        int k = 0;
        while (k < 11 && t.compare(i, special[k].size(), special[k]) != 0) k++;
        if (k < 11) { r += plain[k]; i += special[k].size(); }
        else i++;                              // unknown byte -> skip
    }
    return r;
}

// "G,01,19" -> {"G","01","19"}
vector<string> splitCSV(const string& line)
{
    vector<string> fields;
    string f;
    stringstream s(line);
    while (getline(s, f, ',')) fields.push_back(trim(f));
    return fields;
}

string readLine(const string& prompt)
{
    string in;
    if (!inputClosed) {
        cout << prompt;
        if (!getline(cin, in)) inputClosed = true;
    }
    return inputClosed ? "0" : trim(in);
}

// Number in [lo, hi]; repeats until valid
int readInt(const string& prompt, int lo, int hi)
{
    while (true) {
        string in = readLine(prompt);
        int v;
        if (inputClosed) return lo;
        if (parse(in, v) && v >= lo && v <= hi) return v;
        cout << "  Invalid input! Please enter a number from " << lo << " to " << hi << ".\n";
    }
}

string readNonEmpty(const string& prompt)
{
    while (true) {
        string in = readLine(prompt);
        if (!in.empty()) return in;
        cout << "  Input cannot be empty. Try again.\n";
    }
}

// letters = true: only letters and spaces allowed; false: only digits
bool onlyChars(const string& t, bool letters)
{
    for (char c : t)
        if (letters ? !(isLetter(c) || c == ' ') : !isDigit(c)) return false;
    return true;
}

// DD-MM-YYYY and a real calendar date
bool isValidDate(const string& d)
{
    if (d.size() != 10 || d[2] != '-' || d[5] != '-') return false;
    for (int i = 0; i < 10; i++)
        if (i != 2 && i != 5 && !isDigit(d[i])) return false;
    int day, month, year;
    parse(d.substr(0, 2), day);
    parse(d.substr(3, 2), month);
    parse(d.substr(6, 4), year);
    if (year < 2000 || year > 2100 || month < 1 || month > 12) return false;
    int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0) days[1] = 29;
    return day >= 1 && day <= days[month - 1];
}

void printTitle(const string& title)
{
    cout << "\n==================================================\n  " << title
         << "\n==================================================\n";
}

void pressEnter() { readLine("\nPress Enter to continue..."); }

int fare(double km) { return km <= 6 ? 180 : km <= 11 ? 210 : km <= 19 ? 260 : km <= 27 ? 300 : 330; }

// ============================ 2. DATA LOADING ============================

struct Connection { int target; double km; int seconds; int type; };   // edge; type: 0 walk, 1 ride, 2 ground
struct Station { string code, line, name; vector<Connection> links; };  // vertex: "G01", "G", "Shibuya"
struct Line { string code, name; vector<int> stations; };              // "G", "Ginza Line", stations in order
struct Route { vector<int> path; double km = 0, minutes = 0; int changes = 0; };   // empty path = no route

class MetroNetwork
{
public:
    vector<Station> stations;
    vector<Line> lines;            // sorted by code
    vector<string> typeNames;      // index = type id -> "walk", "ride", "ground"
    int totalConnections = 0, skippedRows = 0;

    // ("G", 1) -> "G01"
    static string makeCode(const string& line, int n) { return line + (n < 10 ? "0" : "") + to_string(n); }

    int findStation(const string& code) const
    {
        for (int i = 0; i < (int)stations.size(); i++)
            if (stations[i].code == code) return i;
        return -1;
    }

    int findLine(const string& code) const
    {
        for (int i = 0; i < (int)lines.size(); i++)
            if (lines[i].code == code) return i;
        return -1;
    }

    // Reads a CSV file into rows of fields; false if the file is missing
    static bool readCSV(const string& path, vector<vector<string>>& rows, string& error)
    {
        ifstream file(path);
        if (!file.is_open()) { error = "Cannot open data file: " + path; return false; }
        rows.clear();
        string row;
        bool firstRow = true;
        while (getline(file, row)) {
            if (firstRow) { row = removeBOM(row); firstRow = false; }   // a BOM can only be at the file start
            row = trim(toPlain(row));                                  // special letters -> plain English
            if (!row.empty()) rows.push_back(splitCSV(row));
        }
        return true;
    }

    // Two-way edge; false if a station code does not exist
    bool connect(const string& a, const string& b, double km, int seconds, int type)
    {
        int u = findStation(a), v = findStation(b);
        if (u == -1 || v == -1) return false;
        stations[u].links.push_back({ v, km, seconds, type });
        stations[v].links.push_back({ u, km, seconds, type });
        totalConnections++;
        return true;
    }

    bool loadAll(const string& folder, string& error)
    {
        stations.clear(); lines.clear(); typeNames.clear();
        totalConnections = skippedRows = 0;
        vector<vector<string>> rows;

        // 1) lines_eng.csv  "G,Ginza Line"  - insertion sort keeps lines ordered by code
        if (!readCSV(folder + "lines_eng.csv", rows, error)) return false;
        for (auto& f : rows) {
            if (f.size() < 2) { skippedRows++; continue; }
            size_t p = 0;
            while (p < lines.size() && lines[p].code < f[0]) p++;
            if (p < lines.size() && lines[p].code == f[0]) lines[p].name = f[1];
            else lines.insert(lines.begin() + p, Line{ f[0], f[1], {} });
        }

        // 2) stations_eng.csv  "G,1,Shibuya"
        if (!readCSV(folder + "stations_eng.csv", rows, error)) return false;
        for (auto& f : rows) {
            int n, li = f.size() >= 3 ? findLine(f[0]) : -1;
            if (li == -1 || !parse(f[1], n)) { skippedRows++; continue; }
            lines[li].stations.push_back((int)stations.size());
            stations.push_back({ makeCode(f[0], n), f[0], f[2], {} });
        }

        // 3) types.csv  "0,walk"
        if (!readCSV(folder + "types.csv", rows, error)) return false;
        for (auto& f : rows) {
            int id;
            if (f.size() < 2 || !parse(f[0], id) || id < 0 || id > 99) { skippedRows++; continue; }
            if ((int)typeNames.size() <= id) typeNames.resize(id + 1, "unknown");
            typeNames[id] = f[1];
        }

        // 4) lines.csv  "line, first no., last no., n distances, n durations" -> train rides
        if (!readCSV(folder + "lines.csv", rows, error)) return false;
        for (auto& f : rows) {
            int first, last;
            if (f.size() < 3 || !parse(f[1], first) || !parse(f[2], last) || last < first ||
                (int)f.size() < 3 + 2 * (last - first)) { skippedRows++; continue; }
            int n = last - first;
            for (int k = 0; k < n; k++) {
                double km, seconds;
                if (!parse(f[3 + k], km) || !parse(f[3 + n + k], seconds) ||
                    !connect(makeCode(f[0], first + k), makeCode(f[0], first + k + 1), km, (int)seconds, 1))
                    skippedRows++;
            }
        }

        // 5) transitions.csv  "from line, from no., to line, to no., type, distance, duration"
        if (!readCSV(folder + "transitions.csv", rows, error)) return false;
        for (auto& f : rows) {
            int a, b, type, seconds;
            double km;
            if (f.size() < 7 || !parse(f[1], a) || !parse(f[3], b) || !parse(f[4], type) ||
                !parse(f[5], km) || !parse(f[6], seconds) ||
                !connect(makeCode(f[0], a), makeCode(f[2], b), km, seconds, type))
                skippedRows++;
        }

        if (stations.empty()) { error = "No stations were loaded. Check the data folder."; return false; }
        return true;
    }

    // ============================ 3. STATION SEARCH ============================

    string lineName(const string& code) const { int i = findLine(code); return i != -1 ? lines[i].name : code; }
    string typeName(int t) const { return (t >= 0 && t < (int)typeNames.size()) ? typeNames[t] : "unknown"; }
    string label(int i) const { return stations[i].name + " (" + stations[i].code + ")"; }   // "Shibuya (G01)"

    // "g1", "G01", "mb3" -> station "G01", "Mb03"; -1 if not found
    int findByCode(const string& in) const
    {
        string letters, digits;
        size_t i = 0;
        while (i < in.size() && isLetter(in[i])) letters += toLower(in[i++]);
        while (i < in.size() && isDigit(in[i]))  digits += in[i++];
        int n;
        if (i != in.size() || letters.empty() || letters.size() > 2 || digits.empty() ||
            digits.size() > 3 || !parse(digits, n)) return -1;
        letters[0] = toUpper(letters[0]);
        return findStation(makeCode(letters, n));
    }

    // Stations whose name equals (exact) or contains the text
    vector<int> findByName(const string& text, bool exact) const
    {
        vector<int> r;
        string key = simplify(text);
        if (key.empty()) return r;
        for (int i = 0; i < (int)stations.size(); i++) {
            string name = simplify(stations[i].name);
            if (exact ? name == key : name.find(key) != string::npos) r.push_back(i);
        }
        return r;
    }

    // Asks for a station by name or code. A name like "Shinjuku" can have several
    // codes (one per line), so all of them are returned. Empty = cancelled.
    vector<int> askForStation(const string& prompt) const
    {
        while (true) {
            string in = readLine(prompt + " (name or code, 0 = cancel): ");
            if (in == "0") return {};
            if (in.empty()) { cout << "  Input cannot be empty.\n"; continue; }

            int byCode = findByCode(in);
            vector<int> found = byCode != -1 ? vector<int>(1, byCode) : findByName(in, true);
            if (!found.empty()) {
                cout << "  -> " << stations[found[0]].name << " [";
                for (size_t i = 0; i < found.size(); i++) cout << (i ? ", " : "") << stations[found[i]].code;
                cout << "]\n";
                return found;
            }
            vector<int> similar = findByName(in, false);
            if (similar.empty()) cout << "  Station \"" << in << "\" does not exist (wrong name or code).\n";
            else cout << "  No exact match. Did you mean:\n";
            for (size_t i = 0; i < similar.size() && i < 10; i++) cout << "     - " << label(similar[i]) << "\n";
        }
    }

    // "    1. Shibuya (G01)        Ginza Line"
    void printRow(int number, int i) const
    {
        cout << "   " << pad(to_string(number), 3, true) << ". " << pad(label(i), 36)
             << lineName(stations[i].line) << "\n";
    }

    void printStationDetails(int index) const
    {
        const Station& st = stations[index];
        vector<string> allLines(1, lineName(st.line));   // unique line names at this station
        printTitle("Station Details");
        cout << "  Station Name   : " << st.name << "\n  Station Code   : " << st.code
             << "\n  Railway Line   : " << lineName(st.line) << "\n\n  Connections:\n";
        for (const Connection& c : st.links) {
            string other = lineName(stations[c.target].line);
            cout << "   - " << pad(typeName(c.type), 6) << " to " << pad(label(c.target), 28) << " " << other;
            if (c.type == 1) cout << "  (" << oneDecimal(c.km) << " km)";
            cout << "\n";
            bool known = false;
            for (const string& s : allLines) known = known || s == other;
            if (c.type != 1 && !known) allLines.push_back(other);   // transfer -> another line here
        }
        cout << "\n  All railway lines available here (" << allLines.size() << "):\n";
        for (const string& s : allLines) cout << "   * " << s << "\n";
        cout << "  Interchange station: " << (allLines.size() > 1 ? "Yes" : "No") << "\n";
    }

    // ============================ 4. ROUTING (Dijkstra) ============================
    // Fastest: cost = minutes.  Fewest changes: +1000 per line change, time breaks ties.

    static double travelMinutes(const Connection& c)
    {
        if (c.seconds > 0) return c.seconds / 60.0;                      // real duration known
        if (c.type == 1) return c.km > 0 ? c.km * RIDE_MIN_PER_KM : DEFAULT_RIDE_MIN;
        return c.type == 2 ? GROUND_MIN : WALK_MIN;
    }

    // Fastest connection from u to v
    const Connection* edge(int u, int v) const
    {
        const Connection* best = nullptr;
        for (const Connection& c : stations[u].links)
            if (c.target == v && (!best || travelMinutes(c) < travelMinutes(*best))) best = &c;
        return best;
    }

    // From all source codes to the cheapest destination code
    Route findRoute(const vector<int>& from, const vector<int>& to, bool fewestChanges) const
    {
        int n = (int)stations.size();
        vector<double> cost(n, INF);
        vector<int> parent(n, -1);
        vector<bool> done(n, false);
        for (int s : from) cost[s] = 0;

        while (true) {
            int u = -1;                               // cheapest station not done yet
            for (int i = 0; i < n; i++)
                if (!done[i] && cost[i] < INF && (u == -1 || cost[i] < cost[u])) u = i;
            if (u == -1) break;
            done[u] = true;
            for (const Connection& c : stations[u].links) {     // relax neighbours
                int v = c.target;
                double w = travelMinutes(c) + (fewestChanges && stations[u].line != stations[v].line ? CHANGE_PENALTY : 0);
                if (!done[v] && cost[u] + w < cost[v]) { cost[v] = cost[u] + w; parent[v] = u; }
            }
        }

        Route r;
        int best = -1;
        for (int d : to)
            if (cost[d] < INF && (best == -1 || cost[d] < cost[best])) best = d;
        if (best == -1) return r;                      // disconnected

        stack<int> st;                                 // parents go backwards, the stack reverses them
        for (int at = best; at != -1; at = parent[at]) st.push(at);
        while (!st.empty()) { r.path.push_back(st.top()); st.pop(); }

        for (size_t i = 1; i < r.path.size(); i++) {
            const Connection* c = edge(r.path[i - 1], r.path[i]);
            r.km += c->km;
            r.minutes += travelMinutes(*c);
            if (stations[r.path[i - 1]].line != stations[r.path[i]].line) r.changes++;
        }
        return r;
    }

    void printRoute(const Route& r, bool fewestChanges) const
    {
        printTitle(fewestChanges ? "Route with FEWEST TRAIN CHANGES" : "FASTEST Route");
        const vector<int>& p = r.path;
        string changeAt;
        cout << "  Board the " << lineName(stations[p[0]].line) << " at " << label(p[0]) << "\n";
        for (size_t i = 0; i < p.size(); i++) {
            printRow(i + 1, p[i]);
            if (i + 1 < p.size() && stations[p[i]].line != stations[p[i + 1]].line) {
                cout << "   >>> CHANGE TRAINS at " << stations[p[i]].name << ": " << typeName(edge(p[i], p[i + 1])->type)
                     << " to the " << lineName(stations[p[i + 1]].line) << "\n";
                changeAt += (changeAt.empty() ? "" : ", ") + stations[p[i]].name;
            }
        }
        cout << "\n  ---------------- Summary ----------------\n"
             << "  From           : " << label(p.front()) << "\n"
             << "  To             : " << label(p.back()) << "\n"
             << "  Stations       : " << p.size() << "\n"
             << "  Total distance : " << oneDecimal(r.km) << " km\n"
             << "  Estimated time : " << (int)(r.minutes + 0.5) << " min (estimated from distance)\n"
             << "  Train changes  : " << r.changes << "\n";
        if (!changeAt.empty()) cout << "  Change at      : " << changeAt << "\n";
    }
};

// ============================ 5. PASSENGERS & RESERVATIONS ============================

struct TravelRecord     // one completed journey
{
    int ticketId, stations, minutes, changes, fare;
    double km;
    string date, from, to, routeType, bookingType, routeCodes;
};

struct Passenger { int id, age; string name, phone; list<TravelRecord> history; };   // history: oldest ... newest

struct Request          // a ticket waiting for the administrator
{
    int ticketId, passengerId, priority;   // priority: 0 Normal, 1 Special Pass, 2 Emergency, 3 VIP
    vector<int> from, to;                  // all codes of start / destination station
    string date, category;
    bool fewestChanges;
};

class MetroSystem
{
    MetroNetwork net;
    list<Passenger> passengers;   // list: pointers stay valid when new passengers are added
    queue<Request> normalQueue;   // FIFO
    list<Request> priorityList;   // sorted: highest priority first, same priority -> FIFO
    int nextPassengerId = 1001, nextTicketId = 5001;

    Passenger* findPassenger(int id)
    {
        for (Passenger& p : passengers)
            if (p.id == id) return &p;
        return nullptr;
    }

    string trip(const Request& q) const { return net.stations[q.from[0]].name + " -> " + net.stations[q.to[0]].name; }

public:
    // ---------------- data loading ----------------
    bool initialize()
    {
        printTitle("Loading Tokyo Metro Dataset");
        const string folders[] = { "data/", "tokyo-metro-data-master/data/",
                                   "tokyo-metro-data-master/tokyo-metro-data-master/data/", "../data/", "../../data/" };
        for (const string& f : folders)
            if (ifstream(f + "stations_eng.csv").is_open() && tryLoad(f)) return true;

        while (true) {
            cout << "Dataset folder not found automatically.\n";
            string f = readNonEmpty("Enter path of the 'data' folder (0 = exit): ");
            if (f == "0") return false;
            if (f.back() != '/' && f.back() != '\\') f += "/";
            if (tryLoad(f)) return true;
        }
    }

    bool tryLoad(const string& folder)
    {
        string error;
        if (!net.loadAll(folder, error)) { cout << "  Error: " << error << "\n"; return false; }
        cout << "  Data folder    : " << folder << "\n  Lines loaded   : " << net.lines.size()
             << "\n  Stations loaded: " << net.stations.size() << "\n  Connections    : " << net.totalConnections << "\n";
        if (net.skippedRows > 0) cout << "  Warning: " << net.skippedRows << " invalid row(s) skipped.\n";
        return true;
    }

    // ---------------- main menu ----------------
    void run()
    {
        while (true) {
            printTitle("TOKYO METRO - Navigation & Management System");
            cout << "  1. Register new passenger\n  2. Explore stations\n  3. Plan a journey\n"
                    "  4. Reserve ticket (normal)\n  5. Reserve ticket (priority: special pass / emergency / VIP)\n"
                    "  6. View travel history\n  7. Administrator panel (process reservations)\n  0. Exit\n";
            int choice = readInt("Enter choice: ", 0, 7);
            if (choice == 0) { cout << "\nThank you for using Tokyo Metro. Goodbye!\n"; return; }
            if (choice == 1) registerPassenger();
            else if (choice == 2) exploreMenu();
            else if (choice == 3) planJourney();
            else if (choice == 7) adminMenu();
            else if (Passenger* p = askForPassenger()) {          // options 4, 5, 6
                if (choice == 6) viewHistory(*p);
                else reserve(*p, choice == 5);
            }
        }
    }

    // ---------------- registration ----------------
    void registerPassenger()
    {
        printTitle("Passenger Registration");
        Passenger p;
        while (true) {
            p.name = readNonEmpty("Full name: ");
            if (inputClosed) return;
            if (onlyChars(p.name, true)) break;
            cout << "  Name must contain letters and spaces only.\n";
        }
        p.age = readInt("Age (1-120): ", 1, 120);
        while (true) {
            p.phone = readNonEmpty("Phone number: ");
            if (inputClosed) return;
            if (p.phone.size() >= 7 && p.phone.size() <= 15 && onlyChars(p.phone, false)) break;
            cout << "  Phone must have 7-15 digits only.\n";
        }
        p.id = nextPassengerId++;
        passengers.push_back(p);
        cout << "\n  Registration successful!\n  Your Passenger ID is: " << p.id
             << "  (needed for ticket reservation and travel history)\n";
        pressEnter();
    }

    // nullptr if nobody is registered, the ID is wrong or the user cancels
    Passenger* askForPassenger()
    {
        if (passengers.empty()) {
            cout << "  No passengers registered yet. Please register first (option 1).\n";
            pressEnter();
            return nullptr;
        }
        int id = readInt("Enter Passenger ID (0 = back): ", 0, 999999);
        if (id == 0) return nullptr;
        Passenger* p = findPassenger(id);
        if (!p) { cout << "  No passenger found with ID " << id << ".\n"; pressEnter(); return nullptr; }
        cout << "  Passenger: " << p->name << "\n";
        return p;
    }

    // ---------------- station exploration ----------------
    void exploreMenu()
    {
        while (true) {
            printTitle("Station Exploration & Search");
            cout << "  1. Search station by name\n  2. Search station by code (e.g. G01)\n"
                    "  3. View all railway lines\n  4. View stations on a line\n  0. Back\n";
            int choice = readInt("Enter choice: ", 0, 4);
            if (choice == 0) return;

            if (choice == 1) {
                string text = readNonEmpty("Enter full or part of station name: ");
                vector<int> m = net.findByName(text, false);
                if (m.empty()) cout << "  No station found matching \"" << text << "\".\n";
                else {
                    cout << "  Found " << m.size() << " station(s):\n";
                    for (size_t i = 0; i < m.size(); i++) net.printRow(i + 1, m[i]);
                    int pick = readInt("Select a station for details (0 = back): ", 0, (int)m.size());
                    if (pick > 0) net.printStationDetails(m[pick - 1]);
                }
            }
            else if (choice == 2) {
                string code = readNonEmpty("Enter station code: ");
                int i = net.findByCode(code);
                if (i == -1) cout << "  Invalid station code \"" << code << "\".\n";
                else net.printStationDetails(i);
            }
            else if (choice == 3) {
                cout << "\n  " << pad("Code", 6) << pad("Line", 32) << "Stations\n";
                for (const Line& l : net.lines)
                    cout << "  " << pad(l.code, 6) << pad(l.name, 32) << l.stations.size() << "\n";
            }
            else {
                for (size_t i = 0; i < net.lines.size(); i++)
                    cout << "   " << pad(to_string(i + 1), 2, true) << ". " << net.lines[i].name << "\n";
                int pick = readInt("Select a line (0 = back): ", 0, (int)net.lines.size());
                if (pick > 0) {
                    cout << "\n  " << net.lines[pick - 1].name << "\n";
                    for (int i : net.lines[pick - 1].stations) cout << "   " << net.label(i) << "\n";
                }
            }
            pressEnter();
        }
    }

    // ---------------- journey planning ----------------

    // Start + destination (must be different stations); false if cancelled
    bool askStations(vector<int>& from, vector<int>& to)
    {
        from = net.askForStation("Starting station");
        while (!from.empty()) {
            to = net.askForStation("Destination station");
            if (to.empty()) return false;
            if (net.stations[from[0]].name != net.stations[to[0]].name) return true;
            cout << "  Destination must be different from the starting station.\n";
        }
        return false;
    }

    bool askFewestChanges()
    {
        cout << "  1. Fastest route (least travel time)\n  2. Fewest train changes\n";
        return readInt("Choose route option: ", 1, 2) == 2;
    }

    void planJourney()
    {
        printTitle("Journey Planning");
        vector<int> from, to;
        if (!askStations(from, to)) return;
        bool fewest = askFewestChanges();
        Route r = net.findRoute(from, to, fewest);
        if (r.path.empty()) cout << "  Sorry, no route exists between these stations (disconnected).\n";
        else { net.printRoute(r, fewest); cout << "  Fare           : " << fare(r.km) << " yen\n"; }
        pressEnter();
    }

    // ---------------- ticket reservation ----------------
    void reserve(Passenger& p, bool isPriority)
    {
        printTitle(isPriority ? "Priority Ticket Reservation" : "Normal Ticket Reservation");
        Request q;
        if (!askStations(q.from, q.to)) return;
        while (true) {
            q.date = readNonEmpty("Travel date (DD-MM-YYYY): ");
            if (inputClosed) return;
            if (isValidDate(q.date)) break;
            cout << "  Invalid date. Example of correct format: 15-12-2026\n";
        }
        q.fewestChanges = askFewestChanges();
        Route r = net.findRoute(q.from, q.to, q.fewestChanges);
        if (r.path.empty()) {
            cout << "  Reservation rejected: no route between these stations.\n";
            pressEnter();
            return;
        }
        q.priority = 0;
        if (isPriority) {
            cout << "  Priority category:\n   1. Special Pass   (priority level 1)\n"
                    "   2. Emergency      (priority level 2)\n   3. VIP            (priority level 3 - highest)\n";
            q.priority = readInt("Choose category: ", 1, 3);
        }
        if (inputClosed) return;               // do not save a half-finished request

        const string categories[] = { "Normal", "Special Pass", "Emergency", "VIP" };
        q.category = categories[q.priority];
        q.ticketId = nextTicketId++;
        q.passengerId = p.id;
        if (isPriority) {                      // insert before the first LOWER priority -> stays sorted
            auto it = priorityList.begin();
            while (it != priorityList.end() && it->priority >= q.priority) ++it;
            priorityList.insert(it, q);
        }
        else normalQueue.push(q);

        cout << "\n  Request submitted! Ticket ID: " << q.ticketId << "\n  Estimated fare: " << fare(r.km)
             << " yen\n  Status: waiting in the " << (isPriority ? "priority" : "normal")
             << " queue for processing by the administrator.\n";
        pressEnter();
    }

    // Removes the next request (priority list or normal queue), books it, saves it to history
    void processNext(bool fromPriority)
    {
        Request q = fromPriority ? priorityList.front() : normalQueue.front();
        if (fromPriority) priorityList.pop_front();
        else normalQueue.pop();

        Passenger* p = findPassenger(q.passengerId);
        if (!p) { cout << "  Ticket " << q.ticketId << " skipped: passenger not found.\n"; return; }
        Route r = net.findRoute(q.from, q.to, q.fewestChanges);
        if (r.path.empty()) { cout << "  Ticket " << q.ticketId << " cancelled: route not available.\n"; return; }

        TravelRecord t;
        t.ticketId = q.ticketId;
        t.date = q.date;
        t.from = net.label(r.path.front());
        t.to = net.label(r.path.back());
        t.routeType = q.fewestChanges ? "Fewest changes" : "Fastest";
        t.bookingType = q.category + (q.priority > 0 ? " (priority " + to_string(q.priority) + ")" : "");
        t.stations = (int)r.path.size();
        t.km = r.km;
        t.minutes = (int)(r.minutes + 0.5);
        t.changes = r.changes;
        t.fare = fare(r.km);
        for (size_t i = 0; i < r.path.size(); i++) t.routeCodes += (i ? " -> " : "") + net.stations[r.path[i]].code;
        p->history.push_back(t);               // newest journey at the end of the list

        cout << "  [OK] Ticket " << t.ticketId << " | " << pad(q.category, 14) << " | " << p->name << " | "
             << t.from << " -> " << t.to << " | " << t.fare << " yen\n";
    }

    void showPending()
    {
        printTitle("Pending Reservations");
        cout << "  Priority queue (" << priorityList.size() << "):\n";
        for (const Request& q : priorityList)
            cout << "   Ticket " << q.ticketId << " | level " << q.priority << " " << pad(q.category, 13)
                 << " | passenger " << q.passengerId << " | " << trip(q) << "\n";
        cout << "\n  Normal queue (" << normalQueue.size() << "):\n";
        for (queue<Request> copy = normalQueue; !copy.empty(); copy.pop())     // copy keeps the original
            cout << "   Ticket " << copy.front().ticketId << " | passenger " << copy.front().passengerId
                 << " | " << trip(copy.front()) << "\n";
    }

    // ---------------- travel history (doubly linked list) ----------------
    void viewHistory(Passenger& p)
    {
        if (p.history.empty()) {
            printTitle("Travel History");
            cout << "  No completed journeys yet.\n";
            pressEnter();
            return;
        }
        int total = (int)p.history.size(), pos = total;
        auto cur = --p.history.end();          // start at the newest journey
        while (true) {
            const TravelRecord& t = *cur;
            printTitle("Journey " + to_string(pos) + " of " + to_string(total));
            cout << "  Ticket ID      : " << t.ticketId << "\n  Journey date   : " << t.date
                 << "\n  From           : " << t.from << "\n  To             : " << t.to
                 << "\n  Route type     : " << t.routeType << "\n  Booking type   : " << t.bookingType
                 << "\n  Stations       : " << t.stations << "\n  Distance       : " << oneDecimal(t.km)
                 << " km\n  Estimated time : " << t.minutes << " min\n  Train changes  : " << t.changes
                 << "\n  Fare           : " << t.fare << " yen\n  Route          : " << t.routeCodes << "\n"
                 << "\n  1. Older   2. Newer   3. Oldest   4. Newest   0. Back\n";
            int choice = readInt("Enter choice: ", 0, 4);
            if (choice == 0) return;
            if (choice == 1) {                 // move backward
                if (pos == 1) cout << "  This is already the oldest journey.\n";
                else { --cur; pos--; }
            }
            else if (choice == 2) {            // move forward
                if (pos == total) cout << "  This is already the newest journey.\n";
                else { ++cur; pos++; }
            }
            else if (choice == 3) { cur = p.history.begin(); pos = 1; }
            else { cur = --p.history.end(); pos = total; }
        }
    }

    // ---------------- administrator ----------------
    void adminMenu()
    {
        while (true) {
            printTitle("Administrator Panel");
            cout << "  Pending: " << priorityList.size() << " priority, " << normalQueue.size() << " normal\n\n"
                 << "  1. Process next NORMAL reservation (first come first served)\n"
                    "  2. Process next PRIORITY reservation (highest priority first)\n"
                    "  3. Process ALL pending reservations (priority first)\n"
                    "  4. View pending reservation queues\n  5. View registered passengers\n"
                    "  6. Network statistics\n  0. Back\n";
            int choice = readInt("Enter choice: ", 0, 6);
            if (choice == 0) return;

            if (choice == 1) {
                if (normalQueue.empty()) cout << "  Normal queue is empty.\n";
                else processNext(false);
            }
            else if (choice == 2) {
                if (priorityList.empty()) cout << "  Priority queue is empty.\n";
                else processNext(true);
            }
            else if (choice == 3) {
                if (priorityList.empty() && normalQueue.empty()) cout << "  No pending reservations.\n";
                while (!priorityList.empty()) processNext(true);    // priority first
                while (!normalQueue.empty()) processNext(false);
            }
            else if (choice == 4) showPending();
            else if (choice == 5) {
                if (passengers.empty()) cout << "  No passengers registered.\n";
                for (const Passenger& p : passengers)
                    cout << "  " << p.id << " | " << pad(p.name, 20) << " | age " << p.age
                         << " | journeys: " << p.history.size() << "\n";
            }
            else {
                int interchanges = 0;          // station codes linked to another line
                for (const Station& s : net.stations)
                    for (const Connection& c : s.links)
                        if (net.stations[c.target].line != s.line) { interchanges++; break; }
                cout << "  Lines              : " << net.lines.size() << "\n  Stations (codes)   : " << net.stations.size()
                     << "\n  Connections        : " << net.totalConnections << "\n  Interchange codes  : " << interchanges
                     << "\n  Registered users   : " << passengers.size() << "\n";
            }
            pressEnter();
        }
    }
};

int main()
{
    MetroSystem app;
    if (!app.initialize()) 
    { cout << "Dataset could not be loaded. Program closed.\n"; return 1; }
    app.run();
    if (inputClosed)
    { cout << "\nProgram stopped: input stream closed.\n";
    return 1; }
    return 0;
}
