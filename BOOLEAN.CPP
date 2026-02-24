#include <algorithm>
#include <array>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

class Expression {
private:
    std::string expression;
    std::size_t position = 0;
    std::array<int, 26> values{};

public:
    Expression() = default;
    explicit Expression(const std::string& source) { setExpression(source); }

    void setExpression(const std::string& source) {
        expression = clean(source);
        position = 0;
    }

    const std::string& getExpression() const { return expression; }

    int variableCount() const {
        std::array<int, 4> used{};
        for (char ch : expression) {
            if (ch >= 'A' && ch <= 'D') {
                used[ch - 'A'] = 1;
            }
        }

        int count = 0;
        for (int index = 0; index < 4; ++index) {
            if (used[index]) {
                count = index + 1;
            }
        }

        if (count == 0) {
            count = 1;
        }

        return count;
    }

    int evaluate(int variableCount, int mask) {
        setValues(variableCount, mask);
        position = 0;
        return parseExpression();
    }

private:
    static bool isVariable(char ch) { return ch >= 'A' && ch <= 'D'; }

    static std::string clean(const std::string& source) {
        std::string result;
        result.reserve(source.size());

        for (char ch : source) {
            if (std::isspace(static_cast<unsigned char>(ch))) {
                continue;
            }
            if (ch >= 'a' && ch <= 'd') {
                result.push_back(static_cast<char>(ch - 'a' + 'A'));
            } else {
                result.push_back(ch);
            }
        }

        return result;
    }

    void setValues(int variableCount, int mask) {
        values.fill(0);
        for (int index = 0; index < variableCount; ++index) {
            int bit = (mask >> (variableCount - 1 - index)) & 1;
            values[index] = bit;
        }
    }

    int peek() const {
        if (position >= expression.size()) {
            return '\0';
        }
        return expression[position];
    }

    int advance() {
        if (position >= expression.size()) {
            return '\0';
        }
        return expression[position++];
    }

    int parseExpression() { return parseOr(); }

    int parseOr() {
        int left = parseAnd();
        while (peek() == '+') {
            advance();
            int right = parseAnd();
            left = (left || right) ? 1 : 0;
        }
        return left;
    }

    int parseAnd() {
        int left = parseNot();

        while (peek() == '.' || peek() == '*' || peek() == '(' || isVariable(static_cast<char>(peek())) ||
               peek() == '!' || peek() == '~' || peek() == '0' || peek() == '1') {
            if (peek() == '.' || peek() == '*') {
                advance();
            }

            int right = parseNot();
            left = (left && right) ? 1 : 0;
        }

        return left;
    }

    int parseNot() {
        bool negate = false;

        while (peek() == '!' || peek() == '~') {
            advance();
            negate = !negate;
        }

        int value = parsePrimary();

        while (peek() == '\'') {
            advance();
            value = value ? 0 : 1;
        }

        if (negate) {
            value = value ? 0 : 1;
        }

        return value;
    }

    int parsePrimary() {
        int current = peek();

        if (current == '(') {
            advance();
            int value = parseExpression();
            if (peek() == ')') {
                advance();
            }
            while (peek() == '\'') {
                advance();
                value = value ? 0 : 1;
            }
            return value;
        }

        if (isVariable(static_cast<char>(current))) {
            advance();
            int value = values[current - 'A'];
            while (peek() == '\'') {
                advance();
                value = value ? 0 : 1;
            }
            return value;
        }

        if (current == '0' || current == '1') {
            advance();
            int value = (current == '1') ? 1 : 0;
            while (peek() == '\'') {
                advance();
                value = value ? 0 : 1;
            }
            return value;
        }

        if (current != '\0') {
            advance();
        }
        return 0;
    }
};

class Operation {
public:
    virtual ~Operation() = default;
    virtual void execute(Expression& expression) = 0;
};

class Simplifier : public Operation {
private:
    static void replaceAll(std::string& value, const std::string& from, const std::string& to) {
        std::size_t position = 0;
        while ((position = value.find(from, position)) != std::string::npos) {
            value.replace(position, from.size(), to);
            position += to.size();
        }
    }

public:
    void execute(Expression& expression) override {
        std::string simplified = expression.getExpression();

        replaceAll(simplified, "A.A", "A");
        replaceAll(simplified, "B.B", "B");
        replaceAll(simplified, "C.C", "C");
        replaceAll(simplified, "D.D", "D");

        replaceAll(simplified, "A+A", "A");
        replaceAll(simplified, "B+B", "B");
        replaceAll(simplified, "C+C", "C");
        replaceAll(simplified, "D+D", "D");

        replaceAll(simplified, "A+1", "1");
        replaceAll(simplified, "B+1", "1");
        replaceAll(simplified, "C+1", "1");
        replaceAll(simplified, "D+1", "1");

        replaceAll(simplified, "A.1", "A");
        replaceAll(simplified, "B.1", "B");
        replaceAll(simplified, "C.1", "C");
        replaceAll(simplified, "D.1", "D");

        replaceAll(simplified, "A.0", "0");
        replaceAll(simplified, "B.0", "0");
        replaceAll(simplified, "C.0", "0");
        replaceAll(simplified, "D.0", "0");

        replaceAll(simplified, "A+0", "A");
        replaceAll(simplified, "B+0", "B");
        replaceAll(simplified, "C+0", "C");
        replaceAll(simplified, "D+0", "D");

        replaceAll(simplified, "A+AB", "A");
        replaceAll(simplified, "B+BC", "B");
        replaceAll(simplified, "C+CD", "C");

        replaceAll(simplified, "A+A'B", "A+B");
        replaceAll(simplified, "B+B'C", "B+C");

        replaceAll(simplified, "++", "+");
        replaceAll(simplified, "..", ".");
        replaceAll(simplified, "+.", "+");
        replaceAll(simplified, ".+", "+");

        std::cout << "\nOriginal   : " << expression.getExpression() << '\n';
        std::cout << "Simplified : " << simplified << "\n\n";
    }
};

class TruthTable : public Operation {
public:
    void execute(Expression& expression) override {
        const int variableCount = expression.variableCount();
        if (variableCount < 1 || variableCount > 4) {
            std::cout << "Error: only 1 to 4 variables are supported.\n";
            return;
        }

        const int rows = 1 << variableCount;

        std::cout << "\nTruth Table\n";
        for (int index = 0; index < variableCount; ++index) {
            std::cout << static_cast<char>('A' + index) << ' ';
        }
        std::cout << "| F\n";

        for (int index = 0; index < variableCount * 2 + 3; ++index) {
            std::cout << '-';
        }
        std::cout << '\n';

        for (int row = 0; row < rows; ++row) {
            for (int column = 0; column < variableCount; ++column) {
                int bit = (row >> (variableCount - 1 - column)) & 1;
                std::cout << bit << ' ';
            }
            std::cout << "| " << expression.evaluate(variableCount, row) << '\n';
        }

        std::cout << '\n';
    }
};

class KMap : public Operation {
private:
    static void print2VariableKMap(const std::vector<int>& truth) {
        std::cout << "\nK-Map (2 variables)\n";
        std::cout << "      B\n";
        std::cout << "      0 1\n";
        std::cout << "A 0  " << truth[0] << ' ' << truth[1] << '\n';
        std::cout << "  1  " << truth[2] << ' ' << truth[3] << "\n\n";
    }

    static void print3VariableKMap(const std::vector<int>& truth) {
        static const int grayOrder[4] = {0, 1, 3, 2};

        std::cout << "\nK-Map (3 variables)\n";
        std::cout << "         BC\n";
        std::cout << "         00 01 11 10\n";

        for (int row = 0; row < 2; ++row) {
            std::cout << "A=" << row << "   ";
            for (int col = 0; col < 4; ++col) {
                int index = row * 4 + grayOrder[col];
                std::cout << truth[index] << "  ";
            }
            std::cout << '\n';
        }

        std::cout << '\n';
    }

    static void print4VariableKMap(const std::vector<int>& truth) {
        static const int grayOrder[4] = {0, 1, 3, 2};

        std::cout << "\nK-Map (4 variables)\n";
        std::cout << "           CD\n";
        std::cout << "           00 01 11 10\n";

        for (int row = 0; row < 4; ++row) {
            std::string rowLabel;
            switch (grayOrder[row]) {
                case 0: rowLabel = "00"; break;
                case 1: rowLabel = "01"; break;
                case 2: rowLabel = "10"; break;
                default: rowLabel = "11"; break;
            }

            std::cout << "AB=" << rowLabel << "   ";
            for (int col = 0; col < 4; ++col) {
                int index = (grayOrder[row] << 2) | grayOrder[col];
                std::cout << truth[index] << "  ";
            }
            std::cout << '\n';
        }

        std::cout << '\n';
    }

public:
    void execute(Expression& expression) override {
        const int variableCount = expression.variableCount();
        if (variableCount < 2 || variableCount > 4) {
            std::cout << "Need 2 to 4 variables for K-Map.\n";
            return;
        }

        const int rows = 1 << variableCount;
        std::vector<int> truth(rows, 0);
        for (int row = 0; row < rows; ++row) {
            truth[row] = expression.evaluate(variableCount, row);
        }

        if (variableCount == 2) {
            print2VariableKMap(truth);
        } else if (variableCount == 3) {
            print3VariableKMap(truth);
        } else {
            print4VariableKMap(truth);
        }
    }
};

class Tool {
private:
    std::string sourceExpression;

    static void printHeader() {
        std::cout << "\n======================================\n";
        std::cout << "          BOOLEAN LOGIC TOOL          \n";
        std::cout << "======================================\n";
        std::cout << "Variables: A-D | Operators: + . * ' ! ~ ()\n\n";
    }

    static void waitForEnter() {
        std::cout << "Press Enter to continue...";
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    void readExpression(Expression& expression) {
        std::cout << "Enter Expression: ";
        std::getline(std::cin, sourceExpression);
        expression.setExpression(sourceExpression);
    }

public:
    void menu() {
        while (true) {
            printHeader();
            std::cout << "1. Simplify\n";
            std::cout << "2. Truth Table\n";
            std::cout << "3. K-Map\n";
            std::cout << "4. Exit\n\n";
            std::cout << "Enter Choice (1-4): ";

            std::string choiceLine;
            std::getline(std::cin, choiceLine);

            int choice = 0;
            if (!choiceLine.empty()) {
                std::istringstream parser(choiceLine);
                parser >> choice;
            }

            if (choice == 4) {
                std::cout << "Exiting...\n";
                break;
            }

            Expression expression;
            readExpression(expression);

            if (choice == 1) {
                Simplifier operation;
                operation.execute(expression);
            } else if (choice == 2) {
                TruthTable operation;
                operation.execute(expression);
            } else if (choice == 3) {
                KMap operation;
                operation.execute(expression);
            } else {
                std::cout << "Invalid Choice!\n\n";
            }

            waitForEnter();
        }
    }
};

int main() {
    Tool tool;
    tool.menu();
    return 0;
}
