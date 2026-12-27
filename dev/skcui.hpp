/* SKCUI - Simple Keyboard Console UI
Copyright (c) 2026 RecompileX
Licensed under the MIT License.
See https://github.com/RecompileX/skcui/blob/main/LICENSE for full licence text. */
#pragma once

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#ifdef _WIN32
#include <conio.h>
#elif defined(__linux__) || defined(__APPLE__)
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#else
#error SKCUI is only supported on Windows, Linux, and Mac Os.
#endif

namespace skcui {
    inline constexpr char KEY_UP = '\x01';
    inline constexpr char KEY_DOWN = '\x02';
    inline constexpr char KEY_ENTER = '\x0A';
    inline constexpr char KEY_ESC = '\x1b';
    inline constexpr char KEY_BACKSPACE = '\x08';

    inline char getKey();
    inline void clearScreen() {
#ifdef SKCUILEGACYCONSOLE
#ifdef _WIN32
        system("cls");
#else
        system("clear");
#endif
#else
        std::cout << "\x1b[H\x1b[2J\x1b[3J" << std::flush;
#endif
    }

    namespace component {
        struct Menu;
        struct Checkbox;
    }

    namespace display {
        void render(component::Menu&);
        void render(component::Checkbox&);
    }

    inline std::string progressBar(float progress, float min, float max,
        std::optional<char> symbol = std::nullopt,
        std::optional<std::size_t> width = std::nullopt) {
        if (min == max) {
            return "{}";
        }
        std::string result = "{";
        if (!symbol)
            symbol = '*';
        if (!width)
            width = 10;
        float x = std::clamp((progress - min) / (max - min), 0.0f, 1.0f);
        if (x != x)
        {
            return "{}";
        }
        std::size_t amount = std::round(x * *width);
        for (std::size_t y = 0; y < amount; y++) {
            result.push_back(*symbol);
        }
        for (std::size_t y = 0; y < *width - amount; y++) {
            result.push_back(' ');
        }
        result.push_back('}');
        return result;
    }

    namespace component {

        struct Text {
            std::string text = " ";
        };

        struct Input {
            std::string value;
            std::string prompt =
                "Prompt not initialized! Set to \"- 1\" to not render a prompt.";
        };

        struct Separator {
            char symbol = '-';
            std::size_t width = 20;
        };

        struct BlankSeparator {
            std::size_t separatorAmount = 1;
        };

        struct ProgressBar {
            char symbol = '*';
            float progress = 0, min = 0, max = 0;
            std::size_t width = 20;
        };

        struct Component {
            using Child =
                std::variant<Text, Input, Separator, BlankSeparator, ProgressBar>;
            std::vector<Child> addOn;

            inline void add(const Child& child) { addOn.push_back(child); }
            inline void remove(std::size_t index) {
                if (index < addOn.size()) {
                    addOn.erase(addOn.begin() + index);
                }
            }
            inline void remove() {
                if (!addOn.empty()) {
                    addOn.pop_back();
                }
            }
            char symbol = '>';
        };

        struct Menu : Component {
            std::vector<std::string> options;
            std::size_t getSelected() { return selected; };

            Menu(std::vector<std::string> opts) : options(std::move(opts)) {}

            template <typename... Labels>
                requires (sizeof...(Labels) > 0 &&
                    (std::constructible_from<std::string, Labels&&> && ...))
                    
            explicit Menu(Labels&&... labels)
                : options{std::string(std::forward<Labels>(labels))...} {}

        private:
            std::size_t selected = 0;
            friend void skcui::display::render(Menu&);
        };

        struct Checkbox : Component {
            std::vector<std::pair<std::string, bool>> checkboxName;
            std::size_t getSelected() { return selected; };

            Checkbox(std::vector<std::pair<std::string, bool>> opts)
                : checkboxName(std::move(opts)) {
            }

            Checkbox(std::initializer_list<std::pair<std::string, bool>> options)
                : checkboxName(options) {}

        private:
            std::size_t selected = 0;
            friend void skcui::display::render(Checkbox&);
        };
    }
    template <typename T, typename... U>
    concept either = (std::same_as<T, U> || ...);

    template <typename T>
    concept isUi =
        either<std::remove_cvref_t<T>, component::Menu, component::Checkbox>;

    namespace display {
    
        inline void subRender(component::Text& text) {
            std::cout << text.text << std::endl;
        }
        inline void subRender(component::Separator& sep) {
            std::cout << std::string(sep.width, sep.symbol) << std::endl;
        }
        inline void subRender(component::BlankSeparator& blankSep) {
            std::cout << std::string(blankSep.separatorAmount, '\n');
        }
        inline void subRender(component::Input& input, component::Menu& menu,
            std::size_t x, char key) {
            if (input.prompt != "- 1") {
                std::cout << input.prompt;
            }
            if (x == menu.getSelected()) {
                if (key == KEY_BACKSPACE) {
                    if (!input.value.empty()) {
                        input.value.pop_back();
                    }
                }
                if (static_cast<unsigned char>(key) >= 32 && key != 127) {
                    input.value += key;
                }
                std::cout << menu.symbol << ' ';
            }
            std::cout << input.value << std::endl;
        }
        inline void subRender(component::Input& input, component::Checkbox& cb,
            std::size_t x, char key) {
            if (input.prompt != "- 1") {
                std::cout << input.prompt;
            }
            if (x == cb.getSelected()) {
                if (key == KEY_BACKSPACE) {
                    if (!input.value.empty()) {
                        input.value.pop_back();
                    }
                }
                if (static_cast<unsigned char>(key) >= 32 && key != 127) {
                    input.value += key;
                }
                std::cout << cb.symbol << ' ';
            }
            std::cout << input.value << std::endl;
        }
        inline void subRender(component::ProgressBar& pb) {
            if (pb.min == pb.max) {
                std::cout << "{}" << std::endl;
                return;
            }
            float x = std::clamp((pb.progress - pb.min) / (pb.max - pb.min), 0.0f, 1.0f);
            if (x != x)
            {
                return;
            }
            std::size_t amount = std::round(x * pb.width);
            std::cout << '{';
            for (std::size_t y = 0; y < amount; y++) {
                std::cout << pb.symbol;
            }
            for (std::size_t y = 0; y < pb.width - amount; y++) {
                std::cout << ' ';
            }
            std::cout << '}' << std::endl;
        }
        inline void render(component::Menu& menu) {
            if (menu.options.empty() && menu.addOn.empty()) {
                return;
            }
            bool running = true;
            std::size_t inputAddonAmount = 0;

            for (std::size_t x = 0; x < menu.addOn.size(); x++) {
                std::visit(
                    [&inputAddonAmount](auto& child) {
                        using Child = std::remove_cvref_t<decltype(child)>;
                        if constexpr (std::is_same_v<Child, component::Input>) {
                            inputAddonAmount++;
                        }
                    },
                    menu.addOn[x]);
            }
            while (running) {
                const char key = getKey();
                clearScreen();
                if (key == KEY_UP && menu.selected > 0) {
                    menu.selected--;
                }
                else if (key == KEY_DOWN &&
                    menu.options.size() + inputAddonAmount > 0 &&
                    menu.selected < menu.options.size() + inputAddonAmount - 1){
                    menu.selected++;
                }
                else if (key == KEY_ENTER && menu.selected < menu.options.size()) {
                    running = false;
                }
                else if (key == KEY_ESC) {
                    running = false;
                }
                for (std::size_t x = 0; x < menu.options.size(); x++) {
                    if (menu.selected == x) {
                        std::cout << menu.symbol << ' ';
                    }
                    std::cout << menu.options[x] << std::endl;
                }
                std::size_t y = 0;
                for (std::size_t x = 0; x < menu.addOn.size(); x++) {
                    std::visit(
                        [&menu, &y, &key](auto& child) {
                            using Child = std::remove_cvref_t<decltype(child)>;
                            if constexpr (std::is_same_v<Child, component::Input>) {
                                subRender(child, menu, menu.options.size() + y, key);
                                y++;
                            }
                            else {
                                subRender(child);
                            }
                        },
                        menu.addOn[x]);
                }
            }
        }
        inline void render(component::Checkbox& cb) {
            if (cb.checkboxName.empty() && cb.addOn.empty())
                return;
            bool running = true;
            std::size_t inputAddonAmount = 0;

            for (std::size_t x = 0; x < cb.addOn.size(); x++) {
                std::visit(
                    [&inputAddonAmount](auto& child) {
                        using Child = std::remove_cvref_t<decltype(child)>;
                        if constexpr (std::is_same_v<Child, component::Input>) {
                            inputAddonAmount++;
                        }
                    },
                    cb.addOn[x]);
            }
            while (running) {
                const char key = getKey();
                clearScreen();
                if (key == KEY_UP && cb.selected > 0) {
                    cb.selected--;
                }
                else if (key == KEY_DOWN &&
                    cb.checkboxName.size() + inputAddonAmount > 0 &&
                    cb.selected < cb.checkboxName.size() + inputAddonAmount - 1){
                    cb.selected++;
                }
                else if (key == KEY_ENTER && cb.selected < cb.checkboxName.size()) {
                    cb.checkboxName[cb.selected].second =
                        !cb.checkboxName[cb.selected].second;
                }
                else if (key == KEY_ESC) {
                    running = false;
                }
                for (std::size_t x = 0; x < cb.checkboxName.size(); x++) {
                    if (cb.selected == x) {
                        std::cout << cb.symbol << ' ';
                    }
                    if (cb.checkboxName[x].second) {
                        std::cout << "[X] " << cb.checkboxName[x].first << std::endl;
                    }
                    else {
                        std::cout << "[ ] " << cb.checkboxName[x].first << std::endl;
                    }
                }
                std::size_t y = 0;
                for (std::size_t x = 0; x < cb.addOn.size(); x++) {
                    std::visit(
                        [&cb, &y, &key](auto& child) {
                            using Child = std::remove_cvref_t<decltype(child)>;
                            if constexpr (std::is_same_v<Child, component::Input>) {
                                subRender(child, cb, cb.checkboxName.size() + y, key);
                                y++;
                            }
                            else {
                                subRender(child);
                            }
                        },
                        cb.addOn[x]);
                }
            }
        }
    }
    inline char getKey() {
#ifdef _WIN32
        while (true) {
            int key = _getch();

            if (key == 0 || key == 224) {
                switch (_getch()) {
                    case 72: return KEY_UP;
                    case 80: return KEY_DOWN;
                    default: continue;
                }
            }

            switch (key) {
                case '\r':
                case '\n': return KEY_ENTER;
                case 8:    return KEY_BACKSPACE;
                case 27:   return KEY_ESC;
            }

            if (key >= 32 && key != 127) {
                return static_cast<char>(key);
            }
        }

#elif defined(__linux__) || defined(__APPLE__)
        termios original{};

        if (tcgetattr(STDIN_FILENO, &original) == -1) {
            return KEY_ESC;
        }

        termios raw = original;
        raw.c_lflag &= ~(ICANON | ECHO);
        raw.c_cc[VMIN] = 1;
        raw.c_cc[VTIME] = 0;

        if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) == -1) {
            return KEY_ESC;
        }

        struct TerminalGuard {
            termios settings;

            ~TerminalGuard() {
                tcsetattr(STDIN_FILENO, TCSANOW, &settings);
            }
        } guard{original};

        auto readNext = [](unsigned char& byte) -> int {
            fd_set input;
            FD_ZERO(&input);
            FD_SET(STDIN_FILENO, &input);

            timeval timeout{};
            timeout.tv_usec = 30000;

            int ready = select(
                STDIN_FILENO + 1, &input, nullptr, nullptr, &timeout
            );

            if (ready <= 0) {
                return ready;
            }

            return read(STDIN_FILENO, &byte, 1) == 1 ? 1 : -1;
        };

        while (true) {
            unsigned char key{};

            // Block until a key is pressed.
            if (read(STDIN_FILENO, &key, 1) != 1) {
                return KEY_ESC;
            }

            switch (key) {
                case '\r':
                case '\n': return KEY_ENTER;
                case 8:
                case 127:  return KEY_BACKSPACE;
            }

            if (key == KEY_ESC) {
                unsigned char prefix{};

                // Distinguish standalone Escape from a key sequence.
                if (readNext(prefix) <= 0) {
                    return KEY_ESC;
                }

                if (prefix != '[' && prefix != 'O') {
                    continue;
                }

                unsigned char byte{};

                // Consume the complete CSI or SS3 sequence.
                while (true) {
                    int status = readNext(byte);

                    if (status < 0) {
                        return KEY_ESC;
                    }

                    if (status == 0) {
                        break;
                    }

                    if (byte >= 0x40 && byte <= 0x7E) {
                        switch (byte) {
                            case 'A': return KEY_UP;
                            case 'B': return KEY_DOWN;
                        }

                        break;
                    }

                    if (byte < 0x20 || byte > 0x3F) {
                        break;
                    }
                }

                // Ignore unsupported keys and resume blocking.
                continue;
            }

            if (key >= 32) {
                return static_cast<char>(key);
            }
        }

#endif
    }
}
