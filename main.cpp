#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <sstream>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#endif

namespace
{
    struct CalculatorState
    {
        std::string buffer;
        std::string status = "ESC aby zakonczyc, Enter wybiera, Backspace cofa.";
    };

    struct EvalResult
    {
        bool ok = false;
        double value = 0.0;
        std::string error;
    };

    constexpr char cp437(int code)
    {
        return static_cast<char>(code);
    }

    struct GridChars
    {
        char topLeft;
        char topMid;
        char topRight;
        char midLeft;
        char midMid;
        char midRight;
        char bottomLeft;
        char bottomMid;
        char bottomRight;
        char horizontal;
        char vertical;
    };

    const GridChars gridChars{
        cp437(218), // top-left corner
        cp437(194), // top intersection
        cp437(191), // top-right corner
        cp437(195), // middle-left intersection
        cp437(197), // center intersection
        cp437(180), // middle-right intersection
        cp437(192), // bottom-left corner
        cp437(193), // bottom intersection
        cp437(217), // bottom-right corner
        cp437(196), // horizontal line
        cp437(179)  // vertical line
    };

    int precedence(char op)
    {
        if (op == '+' || op == '-')
            return 1;
        if (op == '*' || op == '/')
            return 2;
        return -1;
    }

    bool applyOperator(std::vector<double> &values, char op, std::string &error)
    {
        if (values.size() < 2)
        {
            error = "Brakuje argumentow dla operatora.";
            return false;
        }

        double rhs = values.back();
        values.pop_back();
        double lhs = values.back();
        values.pop_back();

        double result = 0.0;
        switch (op)
        {
        case '+':
            result = lhs + rhs;
            break;
        case '-':
            result = lhs - rhs;
            break;
        case '*':
            result = lhs * rhs;
            break;
        case '/':
            if (std::abs(rhs) < 1e-12)
            {
                error = "Dzielenie przez zero.";
                return false;
            }
            result = lhs / rhs;
            break;
        default:
            error = "Nieznany operator.";
            return false;
        }

        values.push_back(result);
        return true;
    }

    std::string formatResult(double value)
    {
        std::ostringstream oss;
        oss.setf(std::ios::fixed);
        oss << std::setprecision(6) << value;
        std::string out = oss.str();

        if (out.find('.') != std::string::npos)
        {
            while (!out.empty() && out.back() == '0')
                out.pop_back();
            if (!out.empty() && out.back() == '.')
                out.pop_back();
        }

        if (out.empty())
            out = "0";

        return out;
    }

    EvalResult evaluateExpression(const std::string &expr)
    {
        EvalResult result;
        if (expr.empty())
        {
            result.error = "Brak wyrazenia do obliczenia.";
            return result;
        }

        std::vector<double> values;
        std::vector<char> ops;
        bool expectingNumber = true;
        size_t i = 0;

        auto skipSpaces = [&](size_t &idx) {
            while (idx < expr.size() && std::isspace(static_cast<unsigned char>(expr[idx])))
                ++idx;
        };

        while (i < expr.size())
        {
            skipSpaces(i);
            if (i >= expr.size())
                break;

            if (expectingNumber)
            {
                bool negative = false;
                if (expr[i] == '-')
                {
                    negative = true;
                    ++i;
                }

                skipSpaces(i);

                if (i >= expr.size() || (!std::isdigit(static_cast<unsigned char>(expr[i])) && expr[i] != '.'))
                {
                    result.error = "Oczekiwano liczby.";
                    return result;
                }

                size_t start = i;
                while (i < expr.size() && (std::isdigit(static_cast<unsigned char>(expr[i])) || expr[i] == '.'))
                    ++i;

                double value = 0.0;
                try
                {
                    value = std::stod(expr.substr(start, i - start));
                }
                catch (...)
                {
                    result.error = "Nie udalo sie odczytac liczby.";
                    return result;
                }

                if (negative)
                    value = -value;

                values.push_back(value);
                expectingNumber = false;
            }
            else
            {
                char op = expr[i];
                if (precedence(op) == -1)
                {
                    result.error = "Nieznany operator.";
                    return result;
                }

                while (!ops.empty() && precedence(ops.back()) >= precedence(op))
                {
                    if (!applyOperator(values, ops.back(), result.error))
                        return result;
                    ops.pop_back();
                }

                ops.push_back(op);
                ++i;
                expectingNumber = true;
            }
        }

        if (expectingNumber)
        {
            result.error = "Wyrazenie konczy sie operatorem.";
            return result;
        }

        while (!ops.empty())
        {
            if (!applyOperator(values, ops.back(), result.error))
                return result;
            ops.pop_back();
        }

        if (values.empty())
        {
            result.error = "Nie znaleziono zadnych liczb.";
            return result;
        }

        result.ok = true;
        result.value = values.back();
        return result;
    }

#ifdef _WIN32
    void enableVirtualTerminal()
    {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut == INVALID_HANDLE_VALUE)
            return;

        DWORD consoleMode = 0;
        if (!GetConsoleMode(hOut, &consoleMode))
            return;

        consoleMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        SetConsoleMode(hOut, consoleMode);
    }
#endif

    std::string padCenter(const std::string &text, int width)
    {
        if (static_cast<int>(text.size()) >= width)
            return text.substr(0, width);

        int total = width - static_cast<int>(text.size());
        int left = total / 2;
        int right = total - left;
        return std::string(left, ' ') + text + std::string(right, ' ');
    }

    void applyBackspace(CalculatorState &state)
    {
        if (state.buffer.empty())
        {
            state.status = "Brak znakow do usuniecia.";
            return;
        }

        state.buffer.pop_back();
        state.status = "Usunieto ostatni znak.";
    }

    void drawUI(const std::vector<std::vector<std::string>> &layout, int row, int col, const CalculatorState &state)
    {
        constexpr int cellWidth = 7;
        const char headerTopLeft = cp437(201);
        const char headerTopRight = cp437(187);
        const char headerBottomLeft = cp437(200);
        const char headerBottomRight = cp437(188);
        const char headerHorizontal = cp437(205);
        const char headerVertical = cp437(186);

        std::cout << "\x1b[2J\x1b[H"; // czysci ekran i ustawia kursor w rogu

        auto drawHeaderLine = [&](char left, char right) {
            std::cout << left << std::string(28, headerHorizontal) << right << "\n";
        };

        drawHeaderLine(headerTopLeft, headerTopRight);
        std::cout << headerVertical << "   Wirtualny kalkulator     " << headerVertical << "\n";
        drawHeaderLine(headerBottomLeft, headerBottomRight);
        std::cout << "\n";

        std::cout << "Wpis  : " << (state.buffer.empty() ? "-" : state.buffer) << "\n";
        std::cout << "Status: " << state.status << "\n\n";

        if (layout.empty())
        {
            std::cout.flush();
            return;
        }

        auto printSeparator = [&](size_t cols, char left, char mid, char right) {
            if (cols == 0)
            {
                std::cout << left << right << "\n";
                return;
            }

            std::cout << left;
            for (size_t i = 0; i < cols; ++i)
            {
                for (int w = 0; w < cellWidth; ++w)
                    std::cout << gridChars.horizontal;
                std::cout << (i + 1 == cols ? right : mid);
            }
            std::cout << "\n";
        };

        const size_t cols = layout.front().size();
        printSeparator(cols, gridChars.topLeft, gridChars.topMid, gridChars.topRight);

        for (size_t r = 0; r < layout.size(); ++r)
        {
            if (layout[r].size() != cols || layout[r].empty())
                continue;

            std::cout << gridChars.vertical;
            for (size_t c = 0; c < cols; ++c)
            {
                const bool focused = static_cast<int>(r) == row && static_cast<int>(c) == col;
                std::string cell = padCenter(layout[r][c], cellWidth);
                if (focused)
                    std::cout << "\x1b[7m"; // odwrocone kolory
                std::cout << cell;
                if (focused)
                    std::cout << "\x1b[0m";
                std::cout << gridChars.vertical;
            }
            std::cout << "\n";

            if (r + 1 == layout.size())
                printSeparator(cols, gridChars.bottomLeft, gridChars.bottomMid, gridChars.bottomRight);
            else
                printSeparator(cols, gridChars.midLeft, gridChars.midMid, gridChars.midRight);
        }

        std::cout.flush();
    }


    void handleButton(const std::string &label, CalculatorState &state)
    {
        if (label == "C")
        {
            state.buffer.clear();
            state.status = "Wyczyszczono wpis.";
        }
        else if (label == "Bk")
        {
            applyBackspace(state);
        }
        else if (label == "=")
        {
            if (state.buffer.empty())
            {
                state.status = "Brak wpisu do obliczenia.";
                return;
            }

            EvalResult eval = evaluateExpression(state.buffer);
            if (eval.ok)
            {
                std::string formatted = formatResult(eval.value);
                state.status = "Wynik: " + formatted;
                state.buffer = formatted;
            }
            else
            {
                state.status = "Blad: " + eval.error;
            }
        }
        else
        {
            state.buffer += label;
            state.status = "Dodano \"" + label + "\".";
        }
    }
}

int main()
{
#ifdef _WIN32
    enableVirtualTerminal();
#endif

    std::vector<std::vector<std::string>> layout = {
        {"Bk", "C", "/", "*"},
        {"7", "8", "9", "-"},
        {"4", "5", "6", "+"},
        {"1", "2", "3", "="},
        {"0", ".", "=", "="},
    };

    CalculatorState state{};
    int row = 0;
    int col = 0;

    drawUI(layout, row, col, state);

    while (true)
    {
#ifdef _WIN32
        int ch = _getch();
#else
        int ch = std::cin.get();
#endif

        if (ch == 27) // ESC
        {
            break;
        }
#ifdef _WIN32
        else if (ch == 0 || ch == 224)
        {
            int arrow = _getch();
            switch (arrow)
            {
            case 72: // Up
                row = (row + static_cast<int>(layout.size()) - 1) % static_cast<int>(layout.size());
                break;
            case 80: // Down
                row = (row + 1) % static_cast<int>(layout.size());
                break;
            case 75: // Left
                col = (col + static_cast<int>(layout[row].size()) - 1) % static_cast<int>(layout[row].size());
                break;
            case 77: // Right
                col = (col + 1) % static_cast<int>(layout[row].size());
                break;
            default:
                break;
            }
        }
#endif
        else if (ch == 8 || ch == 127) // Backspace
        {
            applyBackspace(state);
        }
        else if (ch == '\r' || ch == '\n')
        {
            handleButton(layout[row][col], state);
        }

        drawUI(layout, row, col, state);
    }

    std::cout << "\nDo zobaczenia!\n";
    return 0;
}
