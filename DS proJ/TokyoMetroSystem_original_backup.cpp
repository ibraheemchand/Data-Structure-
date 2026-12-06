/*
 ============================================================================
   Tokyo Metro Passenger Navigation and Management System
   CL2001 - Data Structures Lab  |  Fall 2026 Project
 ----------------------------------------------------------------------------
   A menu-driven console application that loads the Tokyo Metro dataset
   (stations, lines, connections, distances) and lets passengers:
     1. Register and log in                      (Customer Registration)
     2. Load the network from the dataset        (Data Loading & Initialization)
     3. Search stations by name or code          (Station Exploration & Search)
     4. Plan the fastest / fewest-change route   (Journey Planning & Routing)
     5. Reserve tickets (normal + priority)      (Ticket Reservation System)
     6. Browse their past journeys               (Travel History & Navigation)
     7. Use safe menus that never crash          (User Interface & Error Handling)

   Data structures used (all from the C++ STL):
     - Graph (adjacency list: vector<vector<Connection>>) -> metro network
     - unordered_map<string,int>   -> station code  ->  station index
     - map<string,Line>            -> line code     ->  line information
     - map<int,Passenger>          -> passenger ID  ->  passenger record
     - priority_queue (min-heap)   -> Dijkstra's shortest path
     - stack                       -> rebuilding the route in correct order
     - queue                       -> normal reservations (first come first served)
     - priority_queue (max-heap)   -> priority reservations (VIP / emergency ...)
     - list (doubly linked list)   -> travel history (move older / newer)
     - set                         -> unique railway lines at a station
 ============================================================================
*/

#define NOMINMAX            // stop windows.h from defining min/max macros
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <unordered_map>
#include <queue>
#include <stack>
#include <list>
#include <iomanip>
#include <cctype>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>        // only used to show letters like "ō" (Tōzai Line) correctly
#endif

using namespace std;

// ---------------------------------------------------------------------------
// Global constants
// ---------------------------------------------------------------------------
// The dataset does not contain real travel times (all durations are -1),
// so travel time is ESTIMATED from distance using these values.
const double RIDE_MINUTES_PER_KM     = 2.0;    // about 30 km/h average incl. stops
const double DEFAULT_RIDE_MINUTES    = 2.0;    // ride time when distance is unknown
const double WALK_TRANSFER_MINUTES   = 3.0;    // walking between lines inside a station
const double GROUND_TRANSFER_MINUTES = 6.0;    // walking outside (street level) transfer
const double LINE_CHANGE_PENALTY     = 1000.0; // huge cost so "fewest changes" wins first
const double INFINITE_COST           = 1e18;   // "not reachable yet" in Dijkstra


/* ===========================================================================
   SECTION 1 : USER INTERFACE & ERROR HANDLING HELPERS
   Small helper functions for safe input reading and text processing.
   Every input is read as a full line and validated, so wrong input
   (letters instead of numbers, empty text, ...) never crashes the program.
   =========================================================================== */

// Removes spaces / tabs / newline characters from both ends of a string
string trim(const string& text)
{
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == string::npos)
        return "";
    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

// Converts a string to lower case
string toLowerCase(string text)
{
    for (char& ch : text)
        ch = (char)tolower((unsigned char)ch);
    return text;
}

// Keeps only letters and digits in lower case.
// "Omote-sando" -> "omotesando", so users do not need exact spelling of '-'
string simplifyName(const string& text)
{
    string result;
    for (char ch : text)
        if (isalnum((unsigned char)ch))
            result += (char)tolower((unsigned char)ch);
    return result;
}

// Splits one CSV line into fields ("G,01,19" -> {"G","01","19"})
vector<string> splitCSV(const string& line)
{
    vector<string> fields;
    string field;
    stringstream stream(line);
    while (getline(stream, field, ','))
        fields.push_back(trim(field));
    return fields;
}

// Reads one full line from the keyboard (after showing a prompt)
string readLine(const string& prompt)
{
    cout << prompt;
    string input;
    if (!getline(cin, input))                       // input stream closed (Ctrl+Z)
        throw runtime_error("Input stream closed.");
    return trim(input);
}

// Reads a whole number between minValue and maxValue; repeats until valid
int readInt(const string& prompt, int minValue, int maxValue)
{
    while (true)
    {
        string input = readLine(prompt);
        stringstream stream(input);
        int value;
        char extra;
        // valid only if a number was read AND nothing else follows it
        if (stream >> value && !(stream >> extra) && value >= minValue && value <= maxValue)
            return value;
        cout << "  Invalid input! Please enter a number from "
             << minValue << " to " << maxValue << ".\n";
    }
}

// Reads text that is not empty
string readNonEmpty(const string& prompt)
{
    while (true)
    {
        string input = readLine(prompt);
        if (!input.empty())
            return input;
        cout << "  Input cannot be empty. Try again.\n";
    }
}

// Checks if a date is in DD-MM-YYYY format and is a real calendar date
bool isValidDate(const string& date)
{
    if (date.size() != 10 || date[2] != '-' || date[5] != '-')
        return false;

    // all positions except the two '-' must be digits
    for (int i = 0; i < 10; i++)
        if (i != 2 && i != 5 && !isdigit((unsigned char)date[i]))
            return false;

    int day   = stoi(date.substr(0, 2));
    int month = stoi(date.substr(3, 2));
    int year  = stoi(date.substr(6, 4));

    if (year < 2000 || year > 2100 || month < 1 || month > 12)
        return false;

    int daysInMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    bool leapYear = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (leapYear)
        daysInMonth[1] = 29;

    return day >= 1 && day <= daysInMonth[month - 1];
}

// Prints a section title
void printTitle(const string& title)
{
    cout << "\n==================================================\n";
    cout << "  " << title << "\n";
    cout << "==================================================\n";
}

// Waits for the user to press Enter
void pressEnterToContinue()
{
    readLine("\nPress Enter to continue...");
}


/* ===========================================================================
   SECTION 2 : DATA LOADING & INITIALIZATION
   Structures for stations, lines and connections, and the MetroNetwork
   class that reads all CSV files of the dataset and builds the graph.
   =========================================================================== */

// One edge of the graph: a way to go from a station to another station
struct Connection
{
    int    targetIndex;   // index of the station we reach
    double distanceKm;    // distance in km (0 for walking transfers)
    int    durationSec;   // duration in seconds (-1 = unknown in dataset)
    int    typeId;        // 0 = walk, 1 = ride (train), 2 = ground (walk outside)
};

// One vertex of the graph: a station on one railway line
struct Station
{
    string code;          // e.g. "G01"
    string lineCode;      // e.g. "G"
    string nameEn;        // station name (English)
    vector<Connection> connections;   // adjacency list of this station
};

// A railway line
struct Line
{
    string code;                 // e.g. "G"
    string nameEn;               // e.g. "Ginza Line"
    vector<int> stationIndices;  // stations on this line in order
};

// Result of a journey search
struct RouteResult
{
    bool        found = false;
    vector<int> path;            // station indices from source to destination
    double      totalKm = 0;     // total distance
    double      totalMinutes = 0;// estimated total time
    int         lineChanges = 0; // number of train changes
};

class MetroNetwork
{
public:
    vector<Station>            stations;         // all stations (graph vertices)
    unordered_map<string, int> codeToIndex;      // fast lookup by station code
    map<string, Line>          lines;            // all lines sorted by code
    map<int, string>           transitionTypes;  // 0 -> walk, 1 -> ride ...
    int                        totalConnections = 0;
    int                        skippedRows = 0;  // bad rows found while loading

    // ----------------------------------------------------------------------
    // Builds a station code from line code + number: ("G", 1) -> "G01"
    // ----------------------------------------------------------------------
    static string makeStationCode(const string& lineCode, int number)
    {
        return lineCode + (number < 10 ? "0" : "") + to_string(number);
    }

    // ----------------------------------------------------------------------
    // Reads all non-empty lines of a file. Throws an error if file is missing.
    // ----------------------------------------------------------------------
    static vector<string> readDataFile(const string& path)
    {
        ifstream file(path);
        if (!file.is_open())
            throw runtime_error("Cannot open data file: " + path);

        vector<string> rows;
        string row;
        bool firstRow = true;
        while (getline(file, row))
        {
            // remove UTF-8 "BOM" mark that some editors add at file start
            if (firstRow && row.size() >= 3 && row.compare(0, 3, "\xEF\xBB\xBF") == 0)
                row = row.substr(3);
            firstRow = false;

            row = trim(row);
            if (!row.empty())
                rows.push_back(row);
        }
        return rows;
    }

    // ----------------------------------------------------------------------
    // Adds a two-way connection between two station codes.
    // Returns false if one of the stations does not exist.
    // ----------------------------------------------------------------------
    bool addConnection(const string& fromCode, const string& toCode, double distanceKm, int durationSec, int typeId)
    {
        if (codeToIndex.count(fromCode) == 0 || codeToIndex.count(toCode) == 0)
            return false;

        int from = codeToIndex[fromCode];
        int to   = codeToIndex[toCode];
        stations[from].connections.push_back({ to, distanceKm, durationSec, typeId });
        stations[to].connections.push_back({ from, distanceKm, durationSec, typeId });
        totalConnections++;
        return true;
    }

    // ----------------------------------------------------------------------
    // Loads the complete dataset from the given folder
    // ----------------------------------------------------------------------
    void loadAll(const string& folder)
    {
        // clear any old data (in case of reloading)
        stations.clear();
        codeToIndex.clear();
        lines.clear();
        transitionTypes.clear();
        totalConnections = 0;
        skippedRows = 0;

        // 1) English line names:  G,Ginza Line
        for (const string& row : readDataFile(folder + "lines_eng.csv"))
        {
            vector<string> f = splitCSV(row);
            if (f.size() < 2) { skippedRows++; continue; }
            lines[f[0]].code = f[0];
            lines[f[0]].nameEn = f[1];
        }

        // 2) English station names:  G,1,Shibuya  -> creates the stations
        for (const string& row : readDataFile(folder + "stations_eng.csv"))
        {
            vector<string> f = splitCSV(row);
            try
            {
                if (f.size() < 3 || lines.count(f[0]) == 0)
                    throw runtime_error("bad row");

                Station station;
                station.lineCode = f[0];
                station.code     = makeStationCode(f[0], stoi(f[1]));
                station.nameEn   = f[2];

                codeToIndex[station.code] = (int)stations.size();
                lines[f[0]].stationIndices.push_back((int)stations.size());
                stations.push_back(station);
            }
            catch (const exception&) { skippedRows++; }
        }

        // 3) Transition types:  0,walk
        for (const string& row : readDataFile(folder + "types.csv"))
        {
            vector<string> f = splitCSV(row);
            try
            {
                if (f.size() < 2) throw runtime_error("bad row");
                transitionTypes[stoi(f[0])] = f[1];
            }
            catch (const exception&) { skippedRows++; }
        }

        // 4) Train rides along each line:
        //    Line, first no., last no., distances (n values), durations (n values)
        for (const string& row : readDataFile(folder + "lines.csv"))
        {
            vector<string> f = splitCSV(row);
            try
            {
                if (f.size() < 3) throw runtime_error("bad row");
                string lineCode = f[0];
                int first = stoi(f[1]);
                int last  = stoi(f[2]);
                int segments = last - first;          // number of station pairs
                if ((int)f.size() < 3 + 2 * segments) throw runtime_error("missing values");

                // connect each station with the next station on the same line
                for (int k = 0; k < segments; k++)
                {
                    string fromCode = makeStationCode(lineCode, first + k);
                    string toCode   = makeStationCode(lineCode, first + k + 1);
                    double distance = stod(f[3 + k]);
                    int duration    = (int)stod(f[3 + segments + k]);
                    if (!addConnection(fromCode, toCode, distance, duration, 1))
                        skippedRows++;
                }
            }
            catch (const exception&) { skippedRows++; }
        }

        // 5) Transfers between lines:
        //    From line, from no., to line, to no., type, distance, duration
        for (const string& row : readDataFile(folder + "transitions.csv"))
        {
            vector<string> f = splitCSV(row);
            try
            {
                if (f.size() < 7) throw runtime_error("bad row");
                string fromCode = makeStationCode(f[0], stoi(f[1]));
                string toCode   = makeStationCode(f[2], stoi(f[3]));
                if (!addConnection(fromCode, toCode, stod(f[5]), stoi(f[6]), stoi(f[4])))
                    skippedRows++;
            }
            catch (const exception&) { skippedRows++; }
        }

        if (stations.empty())
            throw runtime_error("No stations were loaded. Check the data folder.");
    }

    /* =======================================================================
       SECTION 3 : STATION EXPLORATION & SEARCH
       Functions to find stations by code or by (part of) their name and
       to display the details of one station.
       ======================================================================= */

    // Returns the English name of a line, or the code if unknown
    string lineName(const string& lineCode) const
    {
        auto it = lines.find(lineCode);
        return (it != lines.end()) ? it->second.nameEn : lineCode;
    }

    // Returns the name of a connection type (walk / ride / ground)
    string typeName(int typeId) const
    {
        auto it = transitionTypes.find(typeId);
        return (it != transitionTypes.end()) ? it->second : "unknown";
    }

    // "Shibuya (G01)"
    string stationLabel(int index) const
    {
        return stations[index].nameEn + " (" + stations[index].code + ")";
    }

    // Turns user input like "g1", "G01", "mb3" into a real code "G01", "Mb03".
    // Returns "" if the text does not look like a station code.
    static string normalizeStationCode(const string& input)
    {
        string letters, digits;
        size_t i = 0;
        while (i < input.size() && isalpha((unsigned char)input[i])) letters += input[i++];
        while (i < input.size() && isdigit((unsigned char)input[i])) digits  += input[i++];

        // must be: letters followed by 1-3 digits, nothing else
        if (i != input.size() || letters.empty() || letters.size() > 2 ||
            digits.empty() || digits.size() > 3)
            return "";

        // first letter upper case, rest lower case ("MB" -> "Mb")
        letters = toLowerCase(letters);
        letters[0] = (char)toupper((unsigned char)letters[0]);
        return makeStationCode(letters, stoi(digits));
    }

    // Finds a station by its code, returns -1 if not found
    int findByCode(const string& input) const
    {
        string code = normalizeStationCode(input);
        auto it = codeToIndex.find(code);
        return (it != codeToIndex.end()) ? it->second : -1;
    }

    // Finds all stations whose name CONTAINS the given text
    vector<int> searchByName(const string& text) const
    {
        vector<int> result;
        string key = simplifyName(text);
        if (key.empty()) return result;

        for (int i = 0; i < (int)stations.size(); i++)
            if (simplifyName(stations[i].nameEn).find(key) != string::npos)
                result.push_back(i);
        return result;
    }

    // Converts user input (code OR exact name) into station indices.
    // A name like "Shinjuku" can belong to several lines -> several indices.
    vector<int> resolveStation(const string& input) const
    {
        vector<int> result;

        int byCode = findByCode(input);
        if (byCode != -1)
        {
            result.push_back(byCode);
            return result;
        }

        string key = simplifyName(input);
        for (int i = 0; i < (int)stations.size(); i++)
            if (simplifyName(stations[i].nameEn) == key)
                result.push_back(i);
        return result;
    }

    // Asks the user to enter a station. Returns empty list if user cancels.
    vector<int> askForStation(const string& prompt) const
    {
        while (true)
        {
            string input = readLine(prompt + " (name or code, 0 = cancel): ");
            if (input == "0")
                return vector<int>();
            if (input.empty())
            {
                cout << "  Input cannot be empty.\n";
                continue;
            }

            vector<int> found = resolveStation(input);
            if (!found.empty())
            {
                cout << "  -> " << stations[found[0]].nameEn << " [";
                for (size_t i = 0; i < found.size(); i++)
                    cout << (i > 0 ? ", " : "") << stations[found[i]].code;
                cout << "]\n";
                return found;
            }

            // not found: suggest similar names (if any)
            vector<int> suggestions = searchByName(input);
            if (suggestions.empty())
            {
                cout << "  Station \"" << input << "\" does not exist (wrong name or code).\n";
            }
            else
            {
                cout << "  No exact match. Did you mean:\n";
                for (size_t i = 0; i < suggestions.size() && i < 10; i++)
                    cout << "     - " << stationLabel(suggestions[i]) << "\n";
            }
        }
    }

    // Shows complete information about one station
    void printStationDetails(int index) const
    {
        const Station& st = stations[index];
        set<string> allLines;                   // set keeps line names unique
        allLines.insert(lineName(st.lineCode));

        printTitle("Station Details");
        cout << "  Station Name   : " << st.nameEn << "\n";
        cout << "  Station Code   : " << st.code << "\n";
        cout << "  Railway Line   : " << lineName(st.lineCode) << "\n";

        cout << "\n  Connections:\n";
        // loop over the adjacency list of this station
        for (const Connection& c : st.connections)
        {
            const Station& target = stations[c.targetIndex];
            cout << "   - " << left << setw(6) << typeName(c.typeId) << " to "
                 << left << setw(28) << stationLabel(c.targetIndex)
                 << " " << lineName(target.lineCode);
            if (c.typeId == 1)
                cout << "  (" << fixed << setprecision(1) << c.distanceKm << " km)";
            cout << "\n";

            if (c.typeId != 1)                  // a transfer -> another line here
                allLines.insert(lineName(target.lineCode));
        }

        cout << "\n  All railway lines available here (" << allLines.size() << "):\n";
        for (const string& name : allLines)
            cout << "   * " << name << "\n";
        cout << "  Interchange station: " << (allLines.size() > 1 ? "Yes" : "No") << "\n";
    }

    /* =======================================================================
       SECTION 4 : JOURNEY PLANNING & ROUTING
       Dijkstra's algorithm on the station graph.
         - Fastest route      : cost = estimated travel minutes
         - Fewest changes     : cost = minutes + 1000 for every line change,
                                so a route with fewer changes always wins and
                                time is only used to break ties.
       ======================================================================= */

    // Estimated minutes needed for one connection
    static double connectionMinutes(const Connection& c)
    {
        if (c.durationSec > 0)                  // real duration known
            return c.durationSec / 60.0;
        if (c.typeId == 1)                      // train ride
            return (c.distanceKm > 0) ? c.distanceKm * RIDE_MINUTES_PER_KM : DEFAULT_RIDE_MINUTES;
        if (c.typeId == 2)                      // walk outside
            return GROUND_TRANSFER_MINUTES;
        return WALK_TRANSFER_MINUTES;           // walk inside the station
    }

    // Finds the best (shortest) connection from station u to station v
    const Connection* getConnection(int u, int v) const
    {
        const Connection* best = nullptr;
        for (const Connection& c : stations[u].connections)
            if (c.targetIndex == v && (best == nullptr || connectionMinutes(c) < connectionMinutes(*best)))
                best = &c;
        return best;
    }

    // Dijkstra from all source stations to the nearest destination station
    RouteResult findRoute(const vector<int>& sources, const vector<int>& destinations,
                          bool fewestChanges) const
    {
        int n = (int)stations.size();
        vector<double> cost(n, INFINITE_COST);  // best cost found so far
        vector<int>    parent(n, -1);           // previous station on best path

        // min-heap: (cost, station index) -> smallest cost on top
        priority_queue<pair<double, int>, vector<pair<double, int>>, greater<pair<double, int>>> heap;

        // all codes of the start station are valid starting points
        for (int s : sources)
        {
            cost[s] = 0;
            heap.push({ 0, s });
        }

        // main Dijkstra loop
        while (!heap.empty())
        {
            double currentCost = heap.top().first;
            int u = heap.top().second;
            heap.pop();

            if (currentCost > cost[u])          // old entry, already improved
                continue;

            // relax every neighbour of u
            for (const Connection& c : stations[u].connections)
            {
                int v = c.targetIndex;
                double weight = connectionMinutes(c);
                if (fewestChanges && stations[u].lineCode != stations[v].lineCode)
                    weight += LINE_CHANGE_PENALTY;

                if (cost[u] + weight < cost[v])
                {
                    cost[v] = cost[u] + weight;
                    parent[v] = u;
                    heap.push({ cost[v], v });
                }
            }
        }

        // pick the destination code that was reached with the lowest cost
        RouteResult result;
        int bestTarget = -1;
        for (int d : destinations)
            if (cost[d] < INFINITE_COST && (bestTarget == -1 || cost[d] < cost[bestTarget]))
                bestTarget = d;

        if (bestTarget == -1)                   // no path -> disconnected stations
            return result;

        // rebuild path: walk parents backwards, a stack reverses the order
        stack<int> reversePath;
        for (int at = bestTarget; at != -1; at = parent[at])
            reversePath.push(at);
        while (!reversePath.empty())
        {
            result.path.push_back(reversePath.top());
            reversePath.pop();
        }

        // calculate distance, time and train changes along the path
        for (size_t i = 1; i < result.path.size(); i++)
        {
            int u = result.path[i - 1], v = result.path[i];
            const Connection* c = getConnection(u, v);
            result.totalKm      += c->distanceKm;
            result.totalMinutes += connectionMinutes(*c);
            if (stations[u].lineCode != stations[v].lineCode)
                result.lineChanges++;
        }
        result.found = true;
        return result;
    }

    // Prints a route step by step, showing where to change trains
    void printRoute(const RouteResult& route, bool fewestChanges) const
    {
        printTitle(fewestChanges ? "Route with FEWEST TRAIN CHANGES" : "FASTEST Route");

        const vector<int>& path = route.path;
        vector<string> changeStations;          // where the passenger changes trains

        cout << "  Board the " << lineName(stations[path[0]].lineCode)
             << " at " << stationLabel(path[0]) << "\n";

        for (size_t i = 0; i < path.size(); i++)
        {
            cout << "   " << setw(3) << right << (i + 1) << ". "
                 << left << setw(36) << stationLabel(path[i])
                 << lineName(stations[path[i]].lineCode) << "\n";

            // if the next station is on another line -> train change here
            if (i + 1 < path.size() &&
                stations[path[i]].lineCode != stations[path[i + 1]].lineCode)
            {
                const Connection* c = getConnection(path[i], path[i + 1]);
                cout << "   >>> CHANGE TRAINS at " << stations[path[i]].nameEn
                     << ": " << typeName(c->typeId) << " to the "
                     << lineName(stations[path[i + 1]].lineCode) << "\n";
                changeStations.push_back(stations[path[i]].nameEn);
            }
        }

        cout << "\n  ---------------- Summary ----------------\n";
        cout << "  From           : " << stationLabel(path.front()) << "\n";
        cout << "  To             : " << stationLabel(path.back()) << "\n";
        cout << "  Stations       : " << path.size() << "\n";
        cout << "  Total distance : " << fixed << setprecision(1) << route.totalKm << " km\n";
        cout << "  Estimated time : " << (int)(route.totalMinutes + 0.5) << " min"
             << " (estimated from distance)\n";
        cout << "  Train changes  : " << route.lineChanges << "\n";
        if (!changeStations.empty())
        {
            cout << "  Change at      : ";
            for (size_t i = 0; i < changeStations.size(); i++)
                cout << (i > 0 ? ", " : "") << changeStations[i];
            cout << "\n";
        }
    }
};


/* ===========================================================================
   SECTION 5 : CUSTOMER REGISTRATION  (data types)
   A passenger has an auto-generated ID, personal details and a personal
   travel history stored in a doubly linked list (std::list).
   =========================================================================== */

// One completed journey saved in the travel history
struct TravelRecord
{
    int    ticketId;
    string date;
    string source;          // "Shibuya (G01)"
    string destination;
    string routeType;       // "Fastest" / "Fewest changes"
    string bookingType;     // "Normal" / "VIP (priority 3)" ...
    int    stationCount;
    double distanceKm;
    int    minutes;
    int    lineChanges;
    int    fare;            // in yen
    string routeCodes;      // "G01 -> G02 -> Z02 -> ..."
};

// A registered passenger
struct Passenger
{
    int    id;
    string name;
    int    age;
    string phone;
    list<TravelRecord> history;   // doubly linked list: oldest ... newest
};


/* ===========================================================================
   SECTION 6 : TICKET RESERVATION SYSTEM  (data types)
   Normal requests   -> queue            (first in, first out)
   Priority requests -> priority_queue   (highest priority first,
                                          same priority -> earlier first)
   =========================================================================== */

struct ReservationRequest
{
    int         ticketId;
    int         passengerId;
    vector<int> sourceStations;      // all codes of the start station
    vector<int> destinationStations; // all codes of the destination
    string      travelDate;
    bool        fewestChanges;       // route preference
    int         priority;            // 0 = normal, 1..3 = priority levels
    string      category;            // "Normal", "Special Pass", "Emergency", "VIP"
    int         arrivalNumber;       // order in which request was submitted
};

// Decides which priority request comes first in the priority_queue
struct ComparePriority
{
    bool operator()(const ReservationRequest& a, const ReservationRequest& b) const
    {
        if (a.priority != b.priority)
            return a.priority < b.priority;          // higher priority on top
        return a.arrivalNumber > b.arrivalNumber;    // same priority: earlier first
    }
};

// Simple Tokyo Metro style fare table based on distance
int calculateFare(double distanceKm)
{
    if (distanceKm <= 6)  return 180;
    if (distanceKm <= 11) return 210;
    if (distanceKm <= 19) return 260;
    if (distanceKm <= 27) return 300;
    return 330;
}


/* ===========================================================================
   SECTION 7 : MAIN SYSTEM CLASS
   Connects everything: the network, passengers, reservation queues,
   travel history and all menus.
   =========================================================================== */

class MetroSystem
{
private:
    MetroNetwork   network;
    map<int, Passenger> passengers;                     // passenger ID -> passenger
    queue<ReservationRequest> normalQueue;              // FIFO reservations
    priority_queue<ReservationRequest, vector<ReservationRequest>, ComparePriority> priorityQueue;

    int nextPassengerId = 1001;   // auto-increment IDs
    int nextTicketId    = 5001;
    int arrivalCounter  = 0;      // counts every submitted request

public:
    // ======================== DATA LOADING ================================

    // Tries common folders for the dataset, otherwise asks the user.
    // Returns false if the user gives up.
    bool initialize()
    {
        printTitle("Loading Tokyo Metro Dataset");

        vector<string> candidates = {
            "data/",
            "tokyo-metro-data-master/data/",
            "tokyo-metro-data-master/tokyo-metro-data-master/data/",
            "../data/",
            "../../data/"
        };

        // try each candidate folder until one works
        for (const string& folder : candidates)
        {
            ifstream test(folder + "stations_eng.csv");
            if (test.is_open())
            {
                test.close();
                if (tryLoad(folder))
                    return true;
            }
        }

        // ask the user until loading works or they type 0
        while (true)
        {
            cout << "Dataset folder not found automatically.\n";
            string folder = readNonEmpty("Enter path of the 'data' folder (0 = exit): ");
            if (folder == "0")
                return false;
            if (folder.back() != '/' && folder.back() != '\\')
                folder += "/";
            if (tryLoad(folder))
                return true;
        }
    }

    // Loads the dataset from one folder, prints errors instead of crashing
    bool tryLoad(const string& folder)
    {
        try
        {
            network.loadAll(folder);
            cout << "  Data folder    : " << folder << "\n";
            cout << "  Lines loaded   : " << network.lines.size() << "\n";
            cout << "  Stations loaded: " << network.stations.size() << "\n";
            cout << "  Connections    : " << network.totalConnections << "\n";
            if (network.skippedRows > 0)
                cout << "  Warning: " << network.skippedRows << " invalid row(s) skipped.\n";
            return true;
        }
        catch (const exception& error)
        {
            cout << "  Error: " << error.what() << "\n";
            return false;
        }
    }

    // ======================== MAIN MENU ===================================
    void run()
    {
        while (true)
        {
            printTitle("TOKYO METRO - Navigation & Management System");
            cout << "  1. Register new passenger\n";
            cout << "  2. Explore stations\n";
            cout << "  3. Plan a journey\n";
            cout << "  4. Reserve ticket (normal)\n";
            cout << "  5. Reserve ticket (priority: special pass / emergency / VIP)\n";
            cout << "  6. View travel history\n";
            cout << "  7. Administrator panel (process reservations)\n";
            cout << "  0. Exit\n";

            int choice = readInt("Enter choice: ", 0, 7);
            Passenger* passenger = nullptr;     // used by options 4, 5 and 6

            switch (choice)
            {
            case 1: registerPassenger(); break;
            case 2: exploreMenu();       break;
            case 3: planJourney();       break;
            case 4:
                passenger = askForPassenger();
                if (passenger != nullptr) submitReservation(*passenger, false);
                break;
            case 5:
                passenger = askForPassenger();
                if (passenger != nullptr) submitReservation(*passenger, true);
                break;
            case 6:
                passenger = askForPassenger();
                if (passenger != nullptr) viewTravelHistory(*passenger);
                break;
            case 7: adminMenu();         break;
            case 0:
                cout << "\nThank you for using Tokyo Metro. Goodbye!\n";
                return;
            }
        }
    }

    // ======================== CUSTOMER REGISTRATION =======================

    // Creates a new passenger with validated details
    void registerPassenger()
    {
        printTitle("Passenger Registration");
        Passenger p;

        // name: only letters and spaces
        while (true)
        {
            p.name = readNonEmpty("Full name: ");
            bool valid = true;
            for (char ch : p.name)
                if (!isalpha((unsigned char)ch) && ch != ' ')
                    valid = false;
            if (valid) break;
            cout << "  Name must contain letters and spaces only.\n";
        }

        p.age = readInt("Age (1-120): ", 1, 120);

        // phone: digits only, 7 to 15 digits
        while (true)
        {
            p.phone = readNonEmpty("Phone number: ");
            bool valid = (p.phone.size() >= 7 && p.phone.size() <= 15);
            for (char ch : p.phone)
                if (!isdigit((unsigned char)ch))
                    valid = false;
            if (valid) break;
            cout << "  Phone must have 7-15 digits only.\n";
        }

        p.id = nextPassengerId++;
        passengers[p.id] = p;

        cout << "\n  Registration successful!\n";
        cout << "  Your Passenger ID is: " << p.id
             << "  (needed for ticket reservation and travel history)\n";
        pressEnterToContinue();
    }

    // Asks which passenger is using the feature (by Passenger ID).
    // Returns nullptr if there are no passengers, the ID is wrong, or user cancels.
    Passenger* askForPassenger()
    {
        if (passengers.empty())
        {
            cout << "  No passengers registered yet. Please register first (option 1).\n";
            pressEnterToContinue();
            return nullptr;
        }

        int id = readInt("Enter Passenger ID (0 = back): ", 0, 999999);
        if (id == 0)
            return nullptr;

        auto it = passengers.find(id);
        if (it == passengers.end())
        {
            cout << "  No passenger found with ID " << id << ".\n";
            pressEnterToContinue();
            return nullptr;
        }
        cout << "  Passenger: " << it->second.name << "\n";
        return &it->second;
    }

    // ======================== STATION EXPLORATION =========================
    void exploreMenu()
    {
        while (true)
        {
            printTitle("Station Exploration & Search");
            cout << "  1. Search station by name\n";
            cout << "  2. Search station by code (e.g. G01)\n";
            cout << "  3. View all railway lines\n";
            cout << "  4. View stations on a line\n";
            cout << "  0. Back\n";

            int choice = readInt("Enter choice: ", 0, 4);
            if (choice == 0) return;

            if (choice == 1)            // ---- search by name (partial) ----
            {
                string text = readNonEmpty("Enter full or part of station name: ");
                vector<int> matches = network.searchByName(text);
                if (matches.empty())
                {
                    cout << "  No station found matching \"" << text << "\".\n";
                }
                else
                {
                    cout << "  Found " << matches.size() << " station(s):\n";
                    for (size_t i = 0; i < matches.size(); i++)
                        cout << "   " << setw(3) << right << (i + 1) << ". "
                             << left << setw(36) << network.stationLabel(matches[i])
                             << network.lineName(network.stations[matches[i]].lineCode) << "\n";
                    int pick = readInt("Select a station for details (0 = back): ", 0, (int)matches.size());
                    if (pick > 0)
                        network.printStationDetails(matches[pick - 1]);
                }
            }
            else if (choice == 2)       // ---- search by exact code ----
            {
                string code = readNonEmpty("Enter station code: ");
                int index = network.findByCode(code);
                if (index == -1)
                    cout << "  Invalid station code \"" << code << "\".\n";
                else
                    network.printStationDetails(index);
            }
            else if (choice == 3)       // ---- list all lines ----
            {
                cout << "\n  " << left << setw(6) << "Code" << setw(32) << "Line" << "Stations\n";
                for (const auto& entry : network.lines)
                    cout << "  " << left << setw(6) << entry.first << setw(32)
                         << entry.second.nameEn << entry.second.stationIndices.size() << "\n";
            }
            else                        // ---- stations of one line ----
            {
                vector<string> codes;   // lines numbered for selection
                int number = 1;
                for (const auto& entry : network.lines)
                {
                    cout << "   " << setw(2) << right << number++ << ". " << entry.second.nameEn << "\n";
                    codes.push_back(entry.first);
                }
                int pick = readInt("Select a line (0 = back): ", 0, (int)codes.size());
                if (pick > 0)
                {
                    const Line& line = network.lines[codes[pick - 1]];
                    cout << "\n  " << line.nameEn << "\n";
                    for (int index : line.stationIndices)
                        cout << "   " << network.stationLabel(index) << "\n";
                }
            }
            pressEnterToContinue();
        }
    }

    // ======================== JOURNEY PLANNING ============================

    // Asks the user for source & destination. Returns false if cancelled.
    bool askSourceAndDestination(vector<int>& source, vector<int>& destination)
    {
        source = network.askForStation("Starting station");
        if (source.empty()) return false;

        while (true)
        {
            destination = network.askForStation("Destination station");
            if (destination.empty()) return false;

            // same station name -> no journey needed
            if (network.stations[source[0]].nameEn == network.stations[destination[0]].nameEn)
                cout << "  Destination must be different from the starting station.\n";
            else
                return true;
        }
    }

    // Asks which kind of route the passenger prefers
    bool askRoutePreference()
    {
        cout << "  1. Fastest route (least travel time)\n";
        cout << "  2. Fewest train changes\n";
        return readInt("Choose route option: ", 1, 2) == 2;
    }

    // Plans and prints a route (does not book a ticket)
    void planJourney()
    {
        printTitle("Journey Planning");
        vector<int> source, destination;
        if (!askSourceAndDestination(source, destination))
            return;

        bool fewestChanges = askRoutePreference();
        RouteResult route = network.findRoute(source, destination, fewestChanges);

        if (!route.found)
            cout << "  Sorry, no route exists between these stations (disconnected).\n";
        else
        {
            network.printRoute(route, fewestChanges);
            cout << "  Fare           : " << calculateFare(route.totalKm) << " yen\n";
        }
        pressEnterToContinue();
    }

    // ======================== TICKET RESERVATION ==========================

    // Creates a reservation request and puts it into the correct queue
    void submitReservation(Passenger& p, bool isPriority)
    {
        printTitle(isPriority ? "Priority Ticket Reservation" : "Normal Ticket Reservation");

        ReservationRequest request;
        if (!askSourceAndDestination(request.sourceStations, request.destinationStations))
            return;

        // travel date with validation
        while (true)
        {
            request.travelDate = readNonEmpty("Travel date (DD-MM-YYYY): ");
            if (isValidDate(request.travelDate)) break;
            cout << "  Invalid date. Example of correct format: 15-12-2026\n";
        }

        request.fewestChanges = askRoutePreference();

        // check now that a route really exists
        RouteResult route = network.findRoute(request.sourceStations,
                                              request.destinationStations,
                                              request.fewestChanges);
        if (!route.found)
        {
            cout << "  Reservation rejected: no route between these stations.\n";
            pressEnterToContinue();
            return;
        }

        if (isPriority)
        {
            cout << "  Priority category:\n";
            cout << "   1. Special Pass   (priority level 1)\n";
            cout << "   2. Emergency      (priority level 2)\n";
            cout << "   3. VIP            (priority level 3 - highest)\n";
            request.priority = readInt("Choose category: ", 1, 3);
            string names[] = { "", "Special Pass", "Emergency", "VIP" };
            request.category = names[request.priority];
        }
        else
        {
            request.priority = 0;
            request.category = "Normal";
        }

        request.ticketId      = nextTicketId++;
        request.passengerId   = p.id;
        request.arrivalNumber = ++arrivalCounter;

        if (isPriority)
            priorityQueue.push(request);
        else
            normalQueue.push(request);

        cout << "\n  Request submitted! Ticket ID: " << request.ticketId << "\n";
        cout << "  Estimated fare: " << calculateFare(route.totalKm) << " yen\n";
        cout << "  Status: waiting in the " << (isPriority ? "priority" : "normal")
             << " queue for processing by the administrator.\n";
        pressEnterToContinue();
    }

    // Processes one request: books the route and saves it to travel history
    void processRequest(const ReservationRequest& request)
    {
        auto it = passengers.find(request.passengerId);
        if (it == passengers.end())
        {
            cout << "  Ticket " << request.ticketId << " skipped: passenger not found.\n";
            return;
        }

        RouteResult route = network.findRoute(request.sourceStations,
                                              request.destinationStations,
                                              request.fewestChanges);
        if (!route.found)
        {
            cout << "  Ticket " << request.ticketId << " cancelled: route not available.\n";
            return;
        }

        // build the travel record
        TravelRecord record;
        record.ticketId     = request.ticketId;
        record.date         = request.travelDate;
        record.source       = network.stationLabel(route.path.front());
        record.destination  = network.stationLabel(route.path.back());
        record.routeType    = request.fewestChanges ? "Fewest changes" : "Fastest";
        record.bookingType  = request.category;
        if (request.priority > 0)
            record.bookingType += " (priority " + to_string(request.priority) + ")";
        record.stationCount = (int)route.path.size();
        record.distanceKm   = route.totalKm;
        record.minutes      = (int)(route.totalMinutes + 0.5);
        record.lineChanges  = route.lineChanges;
        record.fare         = calculateFare(route.totalKm);
        for (size_t i = 0; i < route.path.size(); i++)
            record.routeCodes += (i > 0 ? " -> " : "") + network.stations[route.path[i]].code;

        // journey completed -> add at the END of the list (newest)
        it->second.history.push_back(record);

        cout << "  [OK] Ticket " << record.ticketId << " | " << left << setw(14) << request.category
             << " | " << it->second.name << " | " << record.source << " -> "
             << record.destination << " | " << record.fare << " yen\n";
    }

    // Shows the waiting requests of both queues (without removing them)
    void showPendingQueues()
    {
        printTitle("Pending Reservations");

        cout << "  Priority queue (" << priorityQueue.size() << "):\n";
        auto priorityCopy = priorityQueue;      // copy, so original is unchanged
        while (!priorityCopy.empty())
        {
            const ReservationRequest& r = priorityCopy.top();
            cout << "   Ticket " << r.ticketId << " | level " << r.priority << " " << left
                 << setw(13) << r.category << " | passenger " << r.passengerId
                 << " | " << network.stations[r.sourceStations[0]].nameEn << " -> "
                 << network.stations[r.destinationStations[0]].nameEn << "\n";
            priorityCopy.pop();
        }

        cout << "\n  Normal queue (" << normalQueue.size() << "):\n";
        auto normalCopy = normalQueue;
        while (!normalCopy.empty())
        {
            const ReservationRequest& r = normalCopy.front();
            cout << "   Ticket " << r.ticketId << " | passenger " << r.passengerId
                 << " | " << network.stations[r.sourceStations[0]].nameEn << " -> "
                 << network.stations[r.destinationStations[0]].nameEn << "\n";
            normalCopy.pop();
        }
    }

    // ======================== TRAVEL HISTORY ==============================

    // Prints one record of the travel history
    void printTravelRecord(const TravelRecord& r, int position, int total)
    {
        printTitle("Journey " + to_string(position) + " of " + to_string(total));
        cout << "  Ticket ID      : " << r.ticketId << "\n";
        cout << "  Journey date   : " << r.date << "\n";
        cout << "  From           : " << r.source << "\n";
        cout << "  To             : " << r.destination << "\n";
        cout << "  Route type     : " << r.routeType << "\n";
        cout << "  Booking type   : " << r.bookingType << "\n";
        cout << "  Stations       : " << r.stationCount << "\n";
        cout << "  Distance       : " << fixed << setprecision(1) << r.distanceKm << " km\n";
        cout << "  Estimated time : " << r.minutes << " min\n";
        cout << "  Train changes  : " << r.lineChanges << "\n";
        cout << "  Fare           : " << r.fare << " yen\n";
        cout << "  Route          : " << r.routeCodes << "\n";
    }

    // Lets the passenger move through the history like a linked list
    void viewTravelHistory(Passenger& p)
    {
        if (p.history.empty())
        {
            printTitle("Travel History");
            cout << "  No completed journeys yet.\n";
            pressEnterToContinue();
            return;
        }

        int total = (int)p.history.size();
        auto current = prev(p.history.end());   // start at the newest journey
        int position = total;

        while (true)
        {
            printTravelRecord(*current, position, total);
            cout << "\n  1. Older   2. Newer   3. Oldest   4. Newest   0. Back\n";
            int choice = readInt("Enter choice: ", 0, 4);

            if (choice == 0) return;
            if (choice == 1)                    // move backward in the list
            {
                if (current == p.history.begin())
                    cout << "  This is already the oldest journey.\n";
                else { --current; position--; }
            }
            else if (choice == 2)               // move forward in the list
            {
                if (next(current) == p.history.end())
                    cout << "  This is already the newest journey.\n";
                else { ++current; position++; }
            }
            else if (choice == 3)
            {
                current = p.history.begin();
                position = 1;
            }
            else
            {
                current = prev(p.history.end());
                position = total;
            }
        }
    }

    // ======================== ADMINISTRATOR ===============================
    void adminMenu()
    {
        while (true)
        {
            printTitle("Administrator Panel");
            cout << "  Pending: " << priorityQueue.size() << " priority, "
                 << normalQueue.size() << " normal\n\n";
            cout << "  1. Process next NORMAL reservation (first come first served)\n";
            cout << "  2. Process next PRIORITY reservation (highest priority first)\n";
            cout << "  3. Process ALL pending reservations (priority first)\n";
            cout << "  4. View pending reservation queues\n";
            cout << "  5. View registered passengers\n";
            cout << "  6. Network statistics\n";
            cout << "  0. Back\n";

            int choice = readInt("Enter choice: ", 0, 6);
            if (choice == 0) return;

            if (choice == 1)
            {
                if (normalQueue.empty())
                    cout << "  Normal queue is empty.\n";
                else
                {
                    processRequest(normalQueue.front());
                    normalQueue.pop();
                }
            }
            else if (choice == 2)
            {
                if (priorityQueue.empty())
                    cout << "  Priority queue is empty.\n";
                else
                {
                    processRequest(priorityQueue.top());
                    priorityQueue.pop();
                }
            }
            else if (choice == 3)
            {
                if (priorityQueue.empty() && normalQueue.empty())
                    cout << "  No pending reservations.\n";
                // first empty the priority queue, then the normal queue
                while (!priorityQueue.empty())
                {
                    processRequest(priorityQueue.top());
                    priorityQueue.pop();
                }
                while (!normalQueue.empty())
                {
                    processRequest(normalQueue.front());
                    normalQueue.pop();
                }
            }
            else if (choice == 4)
            {
                showPendingQueues();
            }
            else if (choice == 5)
            {
                if (passengers.empty())
                    cout << "  No passengers registered.\n";
                for (const auto& entry : passengers)
                    cout << "  " << entry.first << " | " << left << setw(20) << entry.second.name
                         << " | age " << entry.second.age << " | journeys: "
                         << entry.second.history.size() << "\n";
            }
            else
            {
                // count stations that connect to another line (interchanges)
                int interchanges = 0;
                for (const Station& st : network.stations)
                    for (const Connection& c : st.connections)
                        if (network.stations[c.targetIndex].lineCode != st.lineCode)
                        {
                            interchanges++;
                            break;
                        }
                cout << "  Lines              : " << network.lines.size() << "\n";
                cout << "  Stations (codes)   : " << network.stations.size() << "\n";
                cout << "  Connections        : " << network.totalConnections << "\n";
                cout << "  Interchange codes  : " << interchanges << "\n";
                cout << "  Registered users   : " << passengers.size() << "\n";
            }
            pressEnterToContinue();
        }
    }
};


/* ===========================================================================
   MAIN FUNCTION
   Sets up the console, loads the dataset and starts the main menu.
   Any unexpected error is caught here so the program ends cleanly.
   =========================================================================== */
int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);    // show letters like "ō" correctly on Windows
#endif

    try
    {
        MetroSystem metroSystem;
        if (!metroSystem.initialize())
        {
            cout << "Dataset could not be loaded. Program closed.\n";
            return 1;
        }
        metroSystem.run();
    }
    catch (const exception& error)
    {
        cout << "\nProgram stopped: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
