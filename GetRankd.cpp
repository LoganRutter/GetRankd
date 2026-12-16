#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <unordered_map>
#include <queue>
#include <string>
#include <iomanip>
#include <limits>

using namespace std;

struct PlayerStats {
    string name;
    string team;
    int score;
    int goals;
    int assists;
    int saves;
    int shots;
    int demos;
    double rating;
};

struct Match {
    int number;
    vector<PlayerStats> players;
};

struct PlayerTotals {
    int games = 0;
    int score = 0;
    int goals = 0;
    int assists = 0;
    int saves = 0;
    int shots = 0;
    int demos = 0;
    double ratingSum = 0;
};

struct RatingEntry {
    string name;
    int matchNumber;
    double rating;

    // This tells the priority queue which rating should come first.
    bool operator<(const RatingEntry& other) const {
        return rating < other.rating;
    }
};

// First version of the rating formula. It can be adjusted later.
double calculateRating(const PlayerStats& p) {
    double rating = 2.0;
    rating += p.score * 0.006;
    rating += p.goals * 0.60;
    rating += p.assists * 0.35;
    rating += p.saves * 0.35;
    rating += p.shots * 0.12;
    rating += p.demos * 0.10;

    if (rating > 10.0) rating = 10.0;
    if (rating < 1.0) rating = 1.0;
    return rating;
}

// The input file has one player on each line of a match.
bool loadMatches(const string& filename, vector<Match>& matches) {
    ifstream file(filename);
    if (!file.is_open()) return false;

    string line;
    getline(file, line); // Skip the column names.

    while (getline(file, line)) {
        if (line.empty()) continue;

        stringstream ss(line);
        string pieces[9];
        bool complete = true;

        for (int i = 0; i < 9; i++) {
            if (!getline(ss, pieces[i], ',')) {
                complete = false;
                break;
            }
        }
        if (!complete) continue;

        int matchNumber;
        PlayerStats p;
        stringstream numberStream(pieces[0]);
        if (!(numberStream >> matchNumber) || matchNumber < 1) continue;

        p.name = pieces[1];
        p.team = pieces[2];
        if (p.name.empty() || p.team.empty()) continue;

        // Convert the six stat columns into integers.
        int stats[6];
        bool valid = true;
        for (int i = 0; i < 6; i++) {
            stringstream valueStream(pieces[i + 3]);
            if (!(valueStream >> stats[i]) || stats[i] < 0) {
                valid = false;
                break;
            }
        }
        if (!valid) continue;

        p.score = stats[0];
        p.goals = stats[1];
        p.assists = stats[2];
        p.saves = stats[3];
        p.shots = stats[4];
        p.demos = stats[5];
        p.rating = calculateRating(p);

        // DATA STRUCTURE 1: vector<Match> stores the games.
        // Search for a match number so another player can be added to it.
        bool found = false;
        for (int i = 0; i < (int)matches.size(); i++) {
            if (matches[i].number == matchNumber) {
                matches[i].players.push_back(p);
                found = true;
                break;
            }
        }
        if (!found) {
            Match m;
            m.number = matchNumber;
            m.players.push_back(p);
            matches.push_back(m);
        }
    }
    return true;
}

void buildPlayerTotals(const vector<Match>& matches,
                       unordered_map<string, PlayerTotals>& totals) {
    // DATA STRUCTURE 2: hash table, using the player's name as the key.
    for (int i = 0; i < (int)matches.size(); i++) {
        for (int j = 0; j < (int)matches[i].players.size(); j++) {
            const PlayerStats& p = matches[i].players[j];
            PlayerTotals& t = totals[p.name];
            t.games++;
            t.score += p.score;
            t.goals += p.goals;
            t.assists += p.assists;
            t.saves += p.saves;
            t.shots += p.shots;
            t.demos += p.demos;
            t.ratingSum += p.rating;
        }
    }
}

void buildTopRatings(const vector<Match>& matches,
                     priority_queue<RatingEntry>& topRatings) {
    // DATA STRUCTURE 3: priority queue, highest player rating on top.
    for (int i = 0; i < (int)matches.size(); i++) {
        for (int j = 0; j < (int)matches[i].players.size(); j++) {
            const PlayerStats& p = matches[i].players[j];
            RatingEntry entry;
            entry.name = p.name;
            entry.matchNumber = matches[i].number;
            entry.rating = p.rating;
            topRatings.push(entry);
        }
    }
}

void listMatches(const vector<Match>& matches) {
    cout << "\nLoaded matches:\n";
    for (int i = 0; i < (int)matches.size(); i++) {
        cout << "Match " << matches[i].number << " - "
             << matches[i].players.size() << " players\n";
    }
}

void showMatch(const vector<Match>& matches) {
    int number;
    cout << "Enter match number: ";
    if (!(cin >> number)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return;
    }

    for (int i = 0; i < (int)matches.size(); i++) {
        if (matches[i].number == number) {
            cout << "\nMatch " << number << " ratings:\n";
            cout << fixed << setprecision(2);
            for (int j = 0; j < (int)matches[i].players.size(); j++) {
                const PlayerStats& p = matches[i].players[j];
                cout << p.name << " (" << p.team << ") - "
                     << "Score: " << p.score
                     << ", G: " << p.goals
                     << ", A: " << p.assists
                     << ", Saves: " << p.saves
                     << ", Shots: " << p.shots << ", Demos: " << p.demos
                     << ", Rating: " << p.rating << "/10\n";
            }
            return;
        }
    }
    cout << "Could not find that match.\n";
}

void searchPlayer(const unordered_map<string, PlayerTotals>& totals) {
    string name;
    cout << "Enter player name: ";
    getline(cin >> ws, name);

    // Hash table lookup instead of searching every match again.
    auto it = totals.find(name);
    if (it == totals.end()) {
        cout << "Player not found.\n";
        return;
    }

    const PlayerTotals& t = it->second;
    cout << fixed << setprecision(2);
    cout << "\n" << name << " across " << t.games << " matches:\n";
    cout << "Average score: " << (double)t.score / t.games << "\n";
    cout << "Average goals: " << (double)t.goals / t.games << "\n";
    cout << "Average assists: " << (double)t.assists / t.games << "\n";
    cout << "Average saves: " << (double)t.saves / t.games << "\n";
    cout << "Average shots: " << (double)t.shots / t.games << "\n";
    cout << "Average demos: " << (double)t.demos / t.games << "\n";
    cout << "Total demos: " << t.demos << "\n";
    cout << "Average rating: " << t.ratingSum / t.games << "/10\n";
}

void showTopRatings(priority_queue<RatingEntry> ratings) {
    // Taking a copy means the actual queue is not changed when we pop.
    cout << "\nTop 5 single-match performances:\n";
    cout << fixed << setprecision(2);
    for (int i = 1; i <= 5 && !ratings.empty(); i++) {
        RatingEntry current = ratings.top();
        ratings.pop();
        cout << i << ". " << current.name
             << " - Match " << current.matchNumber
             << " - " << current.rating << "/10\n";
    }
}

// Rank players by their average rating over the entire loaded series.
void showSeries(const unordered_map<string, PlayerTotals>& totals) {
    priority_queue<RatingEntry> rankings;
    for (auto it = totals.begin(); it != totals.end(); it++) {
        RatingEntry entry;
        entry.name = it->first;
        entry.matchNumber = 0;
        entry.rating = it->second.ratingSum / it->second.games;
        rankings.push(entry);
    }
    cout << "\nSeries rankings (average per game):\n";
    cout << fixed << setprecision(2);
    int place = 1;
    while (!rankings.empty()) {
        RatingEntry p = rankings.top();
        rankings.pop();
        const PlayerTotals& t = totals.at(p.name);
        cout << place++ << ". " << p.name << " - " << p.rating << "/10"
             << " | Games: " << t.games
             << " | Score: " << (double)t.score / t.games
             << " | G: " << (double)t.goals / t.games
             << " | A: " << (double)t.assists / t.games
             << " | Saves: " << (double)t.saves / t.games
             << " | Shots: " << (double)t.shots / t.games
             << " | Demos: " << (double)t.demos / t.games << "\n";
    }
}

// Use the hash table to compare two players without searching the matches.
void comparePlayers(const unordered_map<string, PlayerTotals>& totals) {
    string first, second;
    cout << "First player: ";
    getline(cin >> ws, first);
    cout << "Second player: ";
    getline(cin, second);
    auto a = totals.find(first);
    auto b = totals.find(second);
    if (a == totals.end() || b == totals.end()) {
        cout << "Player not found.\n";
        return;
    }
    const PlayerTotals& x = a->second;
    const PlayerTotals& y = b->second;
    cout << fixed << setprecision(2);
    cout << left << setw(18) << "Average" << setw(18) << first << second << "\n";
    cout << setw(18) << "Rating" << setw(18) << x.ratingSum / x.games << y.ratingSum / y.games << "\n";
    cout << setw(18) << "Score" << setw(18) << (double)x.score / x.games << (double)y.score / y.games << "\n";
    cout << setw(18) << "Goals" << setw(18) << (double)x.goals / x.games << (double)y.goals / y.games << "\n";
    cout << setw(18) << "Assists" << setw(18) << (double)x.assists / x.games << (double)y.assists / y.games << "\n";
    cout << setw(18) << "Saves" << setw(18) << (double)x.saves / x.games << (double)y.saves / y.games << "\n";
    cout << setw(18) << "Shots" << setw(18) << (double)x.shots / x.games << (double)y.shots / y.games << "\n";
    cout << setw(18) << "Demos" << setw(18) << (double)x.demos / x.games << (double)y.demos / y.games << "\n";
    cout << right;
}

// Export the existing C++ analysis for the browser interface.
string jsonString(const string& s) {
    string result = "\"";
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') { result += '\\'; result += c; }
        else if (c < 32) { const char* hex = "0123456789abcdef"; result += "\\u00"; result += hex[c / 16]; result += hex[c % 16]; }
        else result += c;
    }
    return result + "\"";
}

void exportAnalysis(const vector<Match>& matches,
                    const unordered_map<string, PlayerTotals>& totals,
                    priority_queue<RatingEntry> top) {
    cout << fixed << setprecision(8) << "{\"matches\":[";
    for (int i = 0; i < (int)matches.size(); i++) {
        if (i) cout << ',';
        cout << "{\"number\":" << matches[i].number << ",\"players\":[";
        for (int j = 0; j < (int)matches[i].players.size(); j++) {
            if (j) cout << ',';
            const PlayerStats& p = matches[i].players[j];
            cout << "{\"name\":" << jsonString(p.name) << ",\"team\":" << jsonString(p.team)
                 << ",\"score\":" << p.score << ",\"goals\":" << p.goals
                 << ",\"assists\":" << p.assists << ",\"saves\":" << p.saves
                 << ",\"shots\":" << p.shots << ",\"demos\":" << p.demos
                 << ",\"rating\":" << p.rating << '}';
        }
        cout << "]}";
    }
    cout << "],\"series\":[";
    priority_queue<RatingEntry> rankings;
    for (auto it = totals.begin(); it != totals.end(); it++) {
        RatingEntry e;
        e.name = it->first; e.matchNumber = 0;
        e.rating = it->second.ratingSum / it->second.games;
        rankings.push(e);
    }
    bool first = true;
    while (!rankings.empty()) {
        RatingEntry e = rankings.top(); rankings.pop();
        const PlayerTotals& t = totals.at(e.name);
        if (!first) cout << ',';
        first = false;
        cout << "{\"name\":" << jsonString(e.name) << ",\"games\":" << t.games
             << ",\"rating\":" << e.rating << ",\"score\":" << (double)t.score/t.games
             << ",\"goals\":" << (double)t.goals/t.games << ",\"assists\":" << (double)t.assists/t.games
             << ",\"saves\":" << (double)t.saves/t.games << ",\"shots\":" << (double)t.shots/t.games
             << ",\"demos\":" << (double)t.demos/t.games << '}';
    }
    cout << "],\"top\":[";
    for (int i = 0; i < 5 && !top.empty(); i++) {
        RatingEntry e = top.top(); top.pop();
        if (i) cout << ',';
        cout << "{\"name\":" << jsonString(e.name) << ",\"match\":" << e.matchNumber
             << ",\"rating\":" << e.rating << '}';
    }
    cout << "]}\n";
}

int main(int argc, char* argv[]) {
    string filename = "sample_stats.csv";
    if (argc > 1) filename = argv[1];

    // Main containers used in the project so far.
    vector<Match> matches;
    unordered_map<string, PlayerTotals> playerTotals;
    priority_queue<RatingEntry> topRatings;

    if (!loadMatches(filename, matches) || matches.empty()) {
        cout << "Could not load match data from " << filename << "\n";
        return 1;
    }

    buildPlayerTotals(matches, playerTotals);
    buildTopRatings(matches, topRatings);

    if (argc > 2 && string(argv[2]) == "--json") {
        exportAnalysis(matches, playerTotals, topRatings);
        return 0;
    }

    cout << "GetRankd! - Rocket League stat analyzer\n";
    cout << "Loaded " << matches.size() << " matches and "
         << playerTotals.size() << " players.\n";

    int choice = -1;
    while (choice != 0) {
        cout << "\n1. List matches\n";
        cout << "2. View match ratings\n";
        cout << "3. Search for a player\n";
        cout << "4. Top 5 performances\n";
        cout << "5. Series rankings\n";
        cout << "6. Compare two players\n";
        cout << "7. Load another series (CSV)\n";
        cout << "0. Exit\n";
        cout << "Choice: ";

        if (!(cin >> choice)) {
            if (cin.eof()) break;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Enter a number.\n";
            continue;
        }

        if (choice == 1) listMatches(matches);
        else if (choice == 2) showMatch(matches);
        else if (choice == 3) searchPlayer(playerTotals);
        else if (choice == 4) showTopRatings(topRatings);
        else if (choice == 5) showSeries(playerTotals);
        else if (choice == 6) comparePlayers(playerTotals);
        else if (choice == 7) {
            string path;
            cout << "CSV filename: ";
            getline(cin >> ws, path);
            vector<Match> newMatches;
            if (!loadMatches(path, newMatches) || newMatches.empty()) {
                cout << "Could not load file. Keeping current series.\n";
            } else {
                matches = newMatches;
                playerTotals.clear();
                topRatings = priority_queue<RatingEntry>();
                buildPlayerTotals(matches, playerTotals);
                buildTopRatings(matches, topRatings);
                cout << "Loaded " << matches.size() << " matches.\n";
            }
        }
        else if (choice == 0) cout << "Goodbye!\n";
        else cout << "That is not an option.\n";
    }
    return 0;
}
