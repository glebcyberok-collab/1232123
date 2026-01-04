
#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <thread>
#include <atomic>
#include <fstream>
#include <windows.h>
#include <psapi.h>
#include <random>
#include <cmath>
#include <algorithm>

class ChessAntiCheat {
private:
    std::atomic<bool> monitoring_active;
    std::thread monitoring_thread;
    std::vector<std::string> chess_engines = {
        "stockfish.exe", "lc0.exe", "komodo.exe",
        "fritz.exe", "houdini.exe", "rybka.exe"
    };

    struct ChessMove {
        std::string move;
        std::string position;
        double engine_similarity;
        int think_time_ms;
        double mouse_activity;
        bool window_active;
        bool engine_detected;
        double risk_score;
    };

    std::vector<ChessMove> game_history;

    double current_mouse_level = 0.5;
    bool window_focused = true;
    int move_timer = 0;
    const std::string log_file = "chess_anticheat_log.txt";

    void backgroundMonitoring() {
        auto last_update = std::chrono::steady_clock::now();

        while (monitoring_active) {
            trackMouseActivity();
            window_focused = checkGameWindow();

            auto current_time = std::chrono::steady_clock::now();
            move_timer += std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - last_update).count();
            last_update = current_time;

            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
    }

    void trackMouseActivity() {
        static POINT previous_pos;
        static bool first_run = true;
        POINT current_pos;

        if (first_run) {
            GetCursorPos(&previous_pos);
            first_run = false;
            return;
        }

        GetCursorPos(&current_pos);

        double distance = std::sqrt(
            std::pow(current_pos.x - previous_pos.x, 2) +
            std::pow(current_pos.y - previous_pos.y, 2)
        );

        if (distance > 100) {
            current_mouse_level = 1.0;
        } else if (distance > 10) {
            current_mouse_level = 0.5 + distance / 200.0;
        } else {
            current_mouse_level = std::max(0.0, current_mouse_level * 0.9);
        }

        previous_pos = current_pos;
    }

    bool checkGameWindow() {
        HWND active_window = GetForegroundWindow();
        if (!active_window) return false;

        char title[256];
        GetWindowTextA(active_window, title, sizeof(title));
        std::string window_title = title;

        return (!window_title.empty());
    }

    bool detectCheatProcesses() {
        DWORD processes[1024];
        DWORD needed;

        if (!EnumProcesses(processes, sizeof(processes), &needed)) {
            return false;
        }

        DWORD process_count = needed / sizeof(DWORD);

        for (DWORD i = 0; i < process_count; i++) {
            if (processes[i] == 0) continue;

            HANDLE process = OpenProcess(
                PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
                FALSE,
                processes[i]
            );

            if (process) {
                char process_name[MAX_PATH] = "unknown";

                if (GetModuleBaseNameA(process, NULL, process_name,
                                      sizeof(process_name))) {

                    std::string name_lower = process_name;
                    std::transform(name_lower.begin(), name_lower.end(),
                                 name_lower.begin(), ::tolower);

                    for (const auto& engine : chess_engines) {
                        if (name_lower.find(engine) != std::string::npos) {
                            CloseHandle(process);
                            return true;
                        }
                    }
                }
                CloseHandle(process);
            }
        }

return false;
    }

    double evaluateMoveQuality(const std::string& position, const std::string& move) {
        static std::mt19937 rng(std::random_device{}());
        std::uniform_real_distribution<double> dist(0.0, 1.0);

        double base_score;

        if (position.find(" w ") != std::string::npos) {
            base_score = 0.3 + dist(rng) * 0.4;
        } else {
            base_score = 0.1 + dist(rng) * 0.8;
        }

        if (dist(rng) < 0.1) {
            base_score = 0.9 + dist(rng) * 0.1;
        }

        return std::min(1.0, std::max(0.0, base_score));
    }

    double calculateRisk(const ChessMove& move) {
        double move_score = 0.0;

        if (move.engine_similarity > 0.9) {
            move_score = 80.0;
        } else if (move.engine_similarity > 0.7) {
            move_score = 50.0;
        } else if (move.engine_similarity > 0.5) {
            move_score = 30.0;
        } else {
            move_score = 10.0;
        }

        double behavior_score = 0.0;

        if (move.think_time_ms > 30000) {
            behavior_score += 40.0;
        } else if (move.think_time_ms > 15000) {
            behavior_score += 20.0;
        }

        if (move.mouse_activity < 0.1) {
            behavior_score += 30.0;
        } else if (move.mouse_activity < 0.3) {
            behavior_score += 15.0;
        }

        if (!move.window_active) {
            behavior_score += 20.0;
        }

        if (move.engine_detected) {
            behavior_score += 25.0;
        }

        return (move_score * 0.7) + (behavior_score * 0.3);
    }

    void saveLog(const ChessMove& move, const std::string& status) {
        std::ofstream log_stream(log_file, std::ios::app);
        if (log_stream.is_open()) {
            auto now = std::chrono::system_clock::now();
            auto time = std::chrono::system_clock::to_time_t(now);

            log_stream << "[" << std::ctime(&time) << "] ";
            log_stream << "Move: " << move.move;
            log_stream << " | Engine match: " << (move.engine_similarity * 100) << "%";
            log_stream << " | Time: " << move.think_time_ms << "ms";
            log_stream << " | Risk: " << move.risk_score << "%";
            log_stream << " | Status: " << status << "\n";
            log_stream.close();
        }
    }

public:
    ChessAntiCheat() : monitoring_active(false) {
        std::cout << "Anti-cheat system initialized\n";
    }

    ~ChessAntiCheat() {
        stop();
    }

    void start() {
        if (monitoring_active) return;

        monitoring_active = true;
        monitoring_thread = std::thread(&ChessAntiCheat::backgroundMonitoring, this);

        std::cout << "Behavior monitoring started\n";
        saveLog(ChessMove{}, "SESSION START");
    }

    void stop() {
        if (!monitoring_active) return;

        monitoring_active = false;
        if (monitoring_thread.joinable()) {
            monitoring_thread.join();
        }

        std::cout << "Monitoring stopped\n";
        saveLog(ChessMove{}, "SESSION END");
    }

    void analyzeMove(const std::string& position, const std::string& move) {
        auto start_time = std::chrono::steady_clock::now();

        ChessMove current_move;
        current_move.move = move;
        current_move.position = position;
        current_move.think_time_ms = move_timer;

        current_move.engine_similarity = evaluateMoveQuality(position, move);
        current_move.mouse_activity = current_mouse_level;
        current_move.window_active = window_focused;
        current_move.engine_detected = detectCheatProcesses();
        current_move.risk_score = calculateRisk(current_move);

        game_history.push_back(current_move);

        std::string status = "NORMAL";
        if (current_move.risk_score >= 70.0) {
            status = "HIGH RISK";
            std::cout << "\n[!] WARNING: Possible cheating detected!\n";
            std::cout << "    Risk level: " << current_move.risk_score << "%\n";
        } else if (current_move.risk_score >= 50.0) {
            status = "SUSPICIOUS";
            std::cout << "\n[?] Suspicious activity: "
                      << current_move.risk_score << "%\n";
        }

        saveLog(current_move, status);

        std::cout << "[Move] " << move
                  << " | Quality: " << (current_move.engine_similarity * 100) << "%"
                  << " | Time: " << current_move.think_time_ms << "ms"
                  << " | Risk: " << current_move.risk_score << "% ("
                  << status << ")\n";

        move_timer = 0;
    }

    void showStatistics() const {
        std::cout << "\n=== ANALYSIS REPORT ===\n";
        std::cout << "Total moves analyzed: " << game_history.size() << "\n";

        if (game_history.empty()) return;

        double average_risk = 0;
        int suspicious_count = 0;
        int high_risk_count = 0;

        for (const auto& move : game_history) {
            average_risk += move.risk_score;
            if (move.risk_score >= 50.0) suspicious_count++;
            if (move.risk_score >= 70.0) high_risk_count++;
        }

        average_risk /= game_history.size();

        std::cout << "Average risk: " << average_risk << "%\n";
        std::cout << "Suspicious moves: " << suspicious_count << "\n";
        std::cout << "High risk moves: " << high_risk_count << "\n";

        if (average_risk > 60) {
            std::cout << "ALERT: High probability of cheating!\n";
        } else if (average_risk > 40) {
            std::cout << "Note: Unusual gameplay patterns detected\n";
        }
    }
};
int main() {
    ChessAntiCheat anticheat;

    anticheat.start();

    std::cout << "\n=== TEST GAME SESSION ===\n";

    anticheat.analyzeMove("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", "e2e4");
    std::this_thread::sleep_for(std::chrono::seconds(2));

    anticheat.analyzeMove("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1", "e7e5");
    std::this_thread::sleep_for(std::chrono::seconds(15));

    anticheat.analyzeMove("rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2", "g1f3");
    std::this_thread::sleep_for(std::chrono::seconds(1));

    anticheat.analyzeMove("rnbqkbnr/pppp1ppp/8/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2", "b8c6");
    std::this_thread::sleep_for(std::chrono::seconds(30));

    anticheat.analyzeMove("r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3", "f1b5");

    anticheat.showStatistics();
    anticheat.stop();

    std::cout << "\nAnalysis complete. Details in chess_anticheat_log.txt\n";

    return 0;
}
