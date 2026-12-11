#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

using Paise = std::int64_t;
constexpr Paise maxExpense = 99'999'999'999;
const std::filesystem::path dataFile = "expenses.txt";

struct Expense {
    std::string description;
    std::string category;
    Paise amount;
};

std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

bool validLabel(const std::string& label, std::size_t maxLength) {
    return !trim(label).empty() && label.size() <= maxLength &&
           std::none_of(label.begin(), label.end(), [](unsigned char ch) {
               return ch < 32 || ch == 127;
           });
}

bool onlyDigits(const std::string& value) {
    return !value.empty() && std::all_of(value.begin(), value.end(), [](char ch) {
        return ch >= '0' && ch <= '9';
    });
}

// Convert decimal rupees directly to integer paise for exact totals.
std::optional<Paise> parseAmount(const std::string& value) {
    const auto point = value.find('.');
    const auto rupees = value.substr(0, point);
    if (rupees.size() > 9 || !onlyDigits(rupees)) {
        return std::nullopt;
    }

    Paise amount = std::stoll(rupees) * 100;
    if (point != std::string::npos) {
        const auto fraction = value.substr(point + 1);
        if (fraction.size() > 2 || !onlyDigits(fraction)) {
            return std::nullopt;
        }
        amount += std::stoll(fraction) * (fraction.size() == 1 ? 10 : 1);
    }
    if (amount == 0) {
        return std::nullopt;
    }
    return amount;
}

std::string formatAmount(Paise amount) {
    std::ostringstream output;
    output << "INR " << amount / 100 << '.'
           << std::setfill('0') << std::setw(2) << amount % 100;
    return output.str();
}

Paise totalOf(const std::vector<Expense>& expenses) {
    return std::accumulate(expenses.begin(), expenses.end(), Paise{0},
                           [](Paise total, const Expense& expense) {
                               return total + expense.amount;
                           });
}

std::vector<Expense> loadExpenses() {
    if (!std::filesystem::exists(dataFile)) {
        return {};
    }

    std::ifstream input(dataFile);
    if (!input) {
        throw std::runtime_error("Could not open expenses.txt.");
    }

    std::vector<Expense> expenses;
    std::string line;
    Paise total = 0;
    // Each line stores a quoted description, quoted category and integer paise.
    while (std::getline(input, line)) {
        std::istringstream row(line);
        Expense expense{};
        if (!(row >> std::quoted(expense.description) >> std::quoted(expense.category)
                  >> expense.amount) ||
            !(row >> std::ws).eof() ||
            !validLabel(expense.description, 60) ||
            !validLabel(expense.category, 30) ||
            expense.amount <= 0 || expense.amount > maxExpense ||
            expense.amount > std::numeric_limits<Paise>::max() - total) {
            throw std::runtime_error("Invalid entry at line " +
                                     std::to_string(expenses.size() + 1) +
                                     " in expenses.txt.");
        }
        total += expense.amount;
        expenses.push_back(std::move(expense));
    }
    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Could not finish reading expenses.txt.");
    }
    return expenses;
}

void saveExpenses(const std::vector<Expense>& expenses) {
    const std::filesystem::path tempFile = "expenses.txt.tmp";
    std::ofstream output(tempFile, std::ios::trunc);
    if (!output) {
        throw std::runtime_error("Could not create the temporary data file.");
    }

    // Write and close the full snapshot before replacing the saved file.
    for (const auto& expense : expenses) {
        output << std::quoted(expense.description) << ' '
               << std::quoted(expense.category) << ' ' << expense.amount << '\n';
    }
    output.close();
    if (!output) {
        throw std::runtime_error("Could not write the temporary data file.");
    }
    std::filesystem::rename(tempFile, dataFile);
}

std::optional<std::string> prompt(const char* message) {
    std::cout << message;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return std::nullopt;
    }
    return trim(line);
}

std::optional<std::string> readLabel(const char* message, std::size_t maxLength) {
    while (const auto label = prompt(message)) {
        if (validLabel(*label, maxLength)) {
            return label;
        }
        std::cout << "Enter text between 1 and " << maxLength
                  << " bytes without tabs or control characters.\n";
    }
    return std::nullopt;
}

void addExpense(std::vector<Expense>& expenses) {
    std::cout << "\nAdd expense\n-----------\n";
    const auto description = readLabel("Description: ", 60);
    if (!description) {
        return;
    }
    const auto category = readLabel("Category: ", 30);
    if (!category) {
        return;
    }

    while (const auto value = prompt("Amount in INR: ")) {
        const auto amount = parseAmount(*value);
        if (!amount) {
            std::cout << "Enter an amount from 0.01 to 999999999.99 "
                         "with up to two decimal places (e.g. 125.50).\n";
            continue;
        }
        if (*amount > std::numeric_limits<Paise>::max() - totalOf(expenses)) {
            std::cout << "This expense would exceed the tracker total limit.\n";
            return;
        }

        expenses.push_back({*description, *category, *amount});
        try {
            saveExpenses(expenses);
            std::cout << "Saved " << formatAmount(*amount)
                      << " under " << *category << ".\n";
        } catch (const std::runtime_error& error) {
            expenses.pop_back();
            std::cout << "Expense could not be saved. " << error.what() << '\n';
        }
        return;
    }
}

void showExpenses(const std::vector<Expense>& expenses) {
    std::cout << "\nSaved expenses\n--------------\n";
    if (expenses.empty()) {
        std::cout << "No expenses yet. Choose Add expense to get started.\n";
        return;
    }

    std::size_t number = 0;
    for (const auto& expense : expenses) {
        std::cout << ++number << ". " << expense.description << " | "
                  << expense.category << " | " << formatAmount(expense.amount) << '\n';
    }
    std::cout << "Total spent: " << formatAmount(totalOf(expenses)) << '\n';
}

void showCategoryTotals(const std::vector<Expense>& expenses) {
    std::cout << "\nCategory totals\n---------------\n";
    if (expenses.empty()) {
        std::cout << "No expenses to summarize yet.\n";
        return;
    }

    // Group labels like Food and food while retaining the first display label.
    std::map<std::string, std::pair<std::string, Paise>> totals;
    for (const auto& expense : expenses) {
        auto key = expense.category;
        std::transform(key.begin(), key.end(), key.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });
        auto entry = totals.try_emplace(key, expense.category, 0).first;
        entry->second.second += expense.amount;
    }
    for (const auto& entry : totals) {
        const auto& [category, amount] = entry.second;
        std::cout << category << " | " << formatAmount(amount) << '\n';
    }
    std::cout << "Total spent: " << formatAmount(totalOf(expenses)) << '\n';
}

void runMenu(std::vector<Expense>& expenses) {
    std::cout << "========================\n"
                 "     Expense Tracker\n"
                 "========================\n";
    // Return to the menu after each action and exit cleanly on end of input.
    while (std::cin) {
        std::cout << "\n1. Add expense\n"
                     "2. View expenses\n"
                     "3. Category totals\n"
                     "4. Exit\n";
        const auto choice = prompt("Choose 1-4: ");
        if (!choice || *choice == "4") {
            break;
        }

        if (*choice == "1") {
            addExpense(expenses);
        } else if (*choice == "2") {
            showExpenses(expenses);
        } else if (*choice == "3") {
            showCategoryTotals(expenses);
        } else {
            std::cout << "Invalid choice. Enter a number from 1 to 4.\n";
        }
    }
    std::cout << "\nGoodbye!\n";
}

}  // namespace

int main() {
    try {
        auto expenses = loadExpenses();
        runMenu(expenses);
    } catch (const std::runtime_error& error) {
        std::cerr << "Expense Tracker could not start. " << error.what() << '\n';
        return 1;
    }
}
