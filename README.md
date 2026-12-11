# Expense Tracker CLI

CodeOrbit Tech SDE Internship · Task 2

A menu-driven terminal app for recording expenses in INR and reviewing spending by category.

## Technologies

C++17 and the C++ standard library. A C++17 compiler is required. There are no third-party libraries.

## Setup and run

Open a terminal in this project folder. Check that `g++ --version` works.

**Linux or macOS**

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic src/main.cpp -o expense_tracker
./expense_tracker
```

**Windows PowerShell with MinGW-w64**

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic src/main.cpp -o expense_tracker.exe
.\expense_tracker.exe
```

## Using the app

| Option | Action |
| --- | --- |
| 1 | Add a description, category and positive amount in INR. |
| 2 | List saved expenses in entry order and show total spending. |
| 3 | Show spending by category and the overall total. |
| 4 | Exit. |

Amounts accept up to two decimal places. Invalid entries show a message and allow a retry. Category names such as `Food` and `food` are grouped together. Amounts are stored as integer paise, so decimal totals are exact.

The app creates `expenses.txt` in the current folder after the first successful save. Relaunch from the same folder to see your expenses. Run one copy per data folder. The data file is excluded from Git.

## Demo walkthrough

1. Start the app and choose **View expenses** with an empty data file or from a fresh folder.
2. Choose **Add expense**. Enter `Lunch` and `Food`. Try `abc` for the amount, then enter `125.50` when prompted again.
3. Add `Coffee` in `food` for `49.50`, then `Metro` in `Transport` for `60`.
4. Show the saved list and category totals. Expect **Food INR 175.00**, **Transport INR 60.00** and **Total INR 235.00**.
5. Exit and relaunch from the same folder. Show that all three expenses are still present.

## GitHub repository

Replace this placeholder with the URL of your dedicated GitHub repository before submission.

`https://github.com/YOUR-USERNAME/task-2-expense-tracker`
