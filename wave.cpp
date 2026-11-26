#include <iostream>
#include <chrono>
#include <thread>
#include <vector>
#include <random>
#include <sys/ioctl.h>
#include <unistd.h>
#include <string>
#include <algorithm>
#include <csignal>
#include <fcntl.h>

void restore_cursor() {
    const char show_cursor[] = "\033[?25h";
    write(STDOUT_FILENO, show_cursor, sizeof(show_cursor) - 1);
}
void signal_handler(int signum) {
    restore_cursor();
    _exit(128 + signum);
}

int get_random(int min_val, int max_val) {
    static thread_local std::mt19937 gen(std::random_device{}());
    std::uniform_int_distribution<int> distrib(min_val, max_val);
    return distrib(gen);
}

std::vector<char> character_row(std::vector<int>& valid_rows, int height) {
    static const char characters[] = {'2', '/', '0', '-', '#', '[', ']'};
    constexpr size_t num_chars = sizeof(characters);

    std::vector<char> output_row(height, ' ');
    for (auto i {0uz}; i < height; ++i) {
        if (valid_rows[static_cast<int>(i)] >= 1) {
            output_row[static_cast<int>(i)] = characters[get_random(0, num_chars - 1)];
        }
    }
    return output_row;
}

int main() {
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);
    std::atexit(restore_cursor);

    std::cout << "\033[?25l";

    int prev_width = 0;
    int prev_height = 0;

    std::vector<int> rows;
    std::vector<std::vector<char>> output_log;
    std::string frame_buffer;

    struct winsize w;
    int height {24};
    int width {80};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == -1) {
        if (ioctl(STDIN_FILENO, TIOCGWINSZ, &w) == -1) {
            int tty_fd = open("/dev/tty", O_RDONLY);
            if (tty_fd != -1) {
                ioctl(tty_fd, TIOCGWINSZ, &w);
                close(tty_fd);
            }
        }
    }

    if (w.ws_row > 0 && w.ws_col > 0) {
        height = std::max(1, static_cast<int>(w.ws_row));
        width = std::max(1, static_cast<int>(w.ws_col));
    }

    rows.resize(height, 0);
    output_log.resize(width, std::vector<char>(height, ' '));
    for (auto& row : output_log) {
        row.resize(height, ' ');
    }

    int current_wave_h {height / 2};
    int direction {1};
    int hold {3};
    bool rising {true};

    while (true) {
        struct winsize w;
        int height {24};
        int width {80};
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == -1) {
            if (ioctl(STDIN_FILENO, TIOCGWINSZ, &w) == -1) {
                int tty_fd = open("/dev/tty", O_RDONLY);
                if (tty_fd != -1) {
                    ioctl(tty_fd, TIOCGWINSZ, &w);
                    close(tty_fd);
                }
            }
        }

        if (w.ws_row > 0 && w.ws_col > 0) {
            height = std::max(1, static_cast<int>(w.ws_row));
            width = std::max(1, static_cast<int>(w.ws_col));
        }

        if (height != prev_height || width != prev_width) {
            rows.resize(height, 0);

            output_log.resize(width, std::vector<char>(height, ' '));

            for (auto& col : output_log) {
                col.resize(height, ' ');
            }
            
            current_wave_h = height / 2;
            direction = 1;
            std::cout << "\033[2J";
            prev_height = height;
            prev_width = width;
        }

 
        double section {static_cast<double>(current_wave_h) / static_cast<double>(height)};
        int curve {};
        if (section <= 0.2) {
            curve = 5;
        }
        else if (section <= 0.3) {
            curve = 3;
        }
        else if (section <= 0.7) {
            curve = 1;
        }
        else if (section <= 0.8) {
            curve = 3;
        }
        else {
            curve = 5;
        }
        
        for (auto i {0uz}; i < (height / 10) + std::max(0, 2 - curve); ++i) {
            rows[current_wave_h + i] = 1;
        }

        std::vector<char> output {};
        for (int i {0}; i < curve; ++i) {
            output = character_row(rows, height);
            output_log.push_back(output);
        }

        for (auto& n : rows) {
            n = 0;
        }

        while (output_log.size() > width) {
            output_log.erase(output_log.begin());
        }

        frame_buffer.clear();
        frame_buffer += "\033[H";

        for (auto row {0uz}; row < height; ++row) {
            for (auto col {0uz}; col < width; ++col) {
                frame_buffer += output_log[col][row];
            }
        }

        std::cout << frame_buffer << std::flush;
        if (section <= 0.2 || section >= 0.8) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        else {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }

        if (section <= 0.2) {
            direction = 1;
        }
        else if (section >= 0.8) {
            direction = -1;
        }
                    
        current_wave_h += direction;




        

    }

    std::cout << "\033[?25h";
    return 0;
}
