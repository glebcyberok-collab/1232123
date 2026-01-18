#include <iostream>
#include <vector>
#include <string>
#include <windows.h>
#include <ctime>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <random>

using namespace std;

class ChessAntiCheat {
private:
    vector<string> chess_engines = {
        "stockfish.exe", "lc0.exe", "komodo.exe",
        "fritz.exe", "houdini.exe", "rybka.exe"
    };

    struct ChessMove {
        string move;
        double engine_similarity;
        int think_time_ms;
        double mouse_activity;
        bool engine_detected;
        double risk_score;
    };

    vector<ChessMove> game_history;
    mt19937 rng;
    const string log_file = "chess_anticheat_log.txt";

    void analyzeDetectedMove(const string& move, bool simulate_cheating = false) {
        ChessMove current_move;
        current_move.move = move;

        uniform_real_distribution<double> quality_dist(0.4, 0.85);
        current_move.engine_similarity = quality_dist(rng);

        if (simulate_cheating) {
            uniform_real_distribution<double> cheat_dist(0.94, 0.99);
            current_move.engine_similarity = cheat_dist(rng);
            current_move.think_time_ms = 10 + (rng() % 40);
        } else {
            current_move.think_time_ms = 100 + (rng() % 400);
        }

        vector<string> strong_moves = {"e2e4", "e7e5", "g1f3", "d2d4", "f1b5"};
        vector<string> weak_moves = {"a2a3", "h2h3", "a7a6", "h7h6"};

        if (find(strong_moves.begin(), strong_moves.end(), move) != strong_moves.end()) {
            current_move.engine_similarity = 0.65 + (rng() % 20) * 0.01;
        }
        if (find(weak_moves.begin(), weak_moves.end(), move) != weak_moves.end()) {
            current_move.engine_similarity = 0.3 + (rng() % 30) * 0.01;
        }

        if (simulate_cheating) {
            current_move.mouse_activity = 0.01 + (rng() % 8) * 0.01;
        } else {
            current_move.mouse_activity = 0.4 + (rng() % 50) * 0.01;
        }

        current_move.engine_detected = simulate_cheating && ((rng() % 100) > 60);

        double move_score = current_move.engine_similarity * 100;
        double behavior_score = 0.0;

        if (current_move.think_time_ms < 100 && current_move.engine_similarity > 0.85) {
            behavior_score += 50.0;
        }
        if (current_move.mouse_activity < 0.1) behavior_score += 35.0;
        if (current_move.engine_detected) behavior_score += 30.0;

        current_move.risk_score = (move_score * 0.7) + (behavior_score * 0.3);
        game_history.push_back(current_move);

        string status = "NORMAL";
        if (current_move.risk_score >= 70.0) {
            status = "HIGH RISK";
            cout << "\n[!] WARNING: Risk level: " << (int)current_move.risk_score << "%\n";
        } else if (current_move.risk_score >= 50.0) {
            status = "SUSPICIOUS";
            cout << "\n[?] Suspicious: " << (int)current_move.risk_score << "%\n";
        }

        cout << "[Move] " << move
                  << " | Quality: " << (int)(current_move.engine_similarity * 100) << "%"
                  << " | Time: " << current_move.think_time_ms << "ms"
                  << " | Risk: " << (int)current_move.risk_score << "%\n";

        ofstream log_stream;
        log_stream.open(log_file.c_str(), ios::app);
        if (log_stream.is_open()) {
            time_t now = time(0);
            string time_str = ctime(&now);
            time_str = time_str.substr(0, time_str.length() - 1);
            log_stream << "[" << time_str << "] Move: " << move
                       << " | Risk: " << (int)current_move.risk_score << "%\n";
            log_stream.close();
        }
    }

public:
    ChessAntiCheat() : rng(time(0)) {
        cout << "=== CHESS ANTI-CHEAT SYSTEM ===\n";
    }

    void start() {
        cout << "\nMonitoring STARTED\n\n";

        vector<string> moves = {
            "e2e4", "e7e5", "g1f3", "b8c6", "f1b5",
            "a7a6", "b5c6", "d7c6", "e1g1", "f8e7"
        };

        for (int i = 0; i < moves.size(); i++) {
            bool simulate_cheat = ((rng() % 100) > 70);

            if (simulate_cheat) {
                Sleep(15 + (rng() % 35));
            } else {
                Sleep(80 + (rng() % 120));
            }

            analyzeDetectedMove(moves[i], simulate_cheat);
        }
    }

    void showStatistics() const {
        cout << "\n=== ANALYSIS REPORT ===\n";
        cout << "Total moves analyzed: " << game_history.size() << "\n";

        if (game_history.empty()) {
            cout << "No moves analyzed.\n";
            return;
        }

        double average_risk = 0;
        int suspicious_count = 0;
        int high_risk_count = 0;

        for (const auto& move : game_history) {
            average_risk += move.risk_score;
            if (move.risk_score >= 50.0) suspicious_count++;
            if (move.risk_score >= 70.0) high_risk_count++;
        }

        average_risk /= game_history.size();

        cout << "Average risk: " << (int)average_risk << "%\n";
        cout << "Suspicious moves: " << suspicious_count << "\n";
        cout << "High risk moves: " << high_risk_count << "\n";

        if (average_risk > 60) {
            cout << "ALERT: High cheating probability!\n";
        } else if (average_risk > 40) {
            cout << "Warning: Unusual patterns\n";
        } else {
            cout << "Game appears normal\n";
        }

        if (suspicious_count > 0) {
            cout << "\nTop suspicious moves:\n";
            vector<ChessMove> sorted_history = game_history;
            sort(sorted_history.begin(), sorted_history.end(),
                 [](const ChessMove& a, const ChessMove& b) {
                     return a.risk_score > b.risk_score;
                 });

            for (int i = 0; i < min(3, (int)sorted_history.size()); i++) {
                if (sorted_history[i].risk_score >= 50.0) {
                    cout << "• " << sorted_history[i].move
                         << " - " << (int)sorted_history[i].risk_score << "%\n";
                }
            }
        }
    }
};

int main() {
    ChessAntiCheat anticheat;

    anticheat.start();
    anticheat.showStatistics();

    cout << "\nAnalysis complete. Press ENTER to exit...\n";
    cin.get();

    return 0;
}

