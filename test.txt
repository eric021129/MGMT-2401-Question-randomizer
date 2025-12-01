#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <regex>
#include <algorithm>
#include <numeric>
#include <random>
#include <cctype>
#include <sstream>
#include <cstdlib>
#include <unordered_map>

using namespace std;

// Adjust to your terminal width
const int TERM_WIDTH = 80;

// ---- Data structure for a question ----
struct Question {
    int number;
    string text;              // question text (without "1)")
    vector<string> choices;   // lines like "A) ...", "B) ...", etc.
    char answer;              // 'A'..'D' (or other single letters if needed)
};

// ---- Utility: clear screen ----
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// ---- Word wrapping ----
vector<string> wrap_text(const string& text, int maxWidth) {
    vector<string> lines;
    istringstream iss(text);
    string word;
    string line;

    while (iss >> word) {
        if (line.empty()) {
            line = word;
        } else {
            if ((int)line.size() + 1 + (int)word.size() <= maxWidth) {
                line += " " + word;
            } else {
                lines.push_back(line);
                line = word;
            }
        }
    }

    if (!line.empty()) {
        lines.push_back(line);
    }

    return lines;
}

// ---- Center one line ----
string center_line(const string& s) {
    if ((int)s.size() >= TERM_WIDTH) return s;
    int padding = (TERM_WIDTH - static_cast<int>(s.size())) / 2;
    return string(padding, ' ') + s;
}

// ---- Print block centered (with wrapping) ----
void print_centered_wrapped(const string& text) {
    int wrapWidth = TERM_WIDTH - 4;
    vector<string> wrapped = wrap_text(text, wrapWidth);
    for (const auto& line : wrapped) {
        cout << center_line(line) << '\n';
    }
}

// ---- Print block left-indented (with wrapping) ----
void print_left_wrapped(const string& text, int indent = 4) {
    int wrapWidth = TERM_WIDTH - indent - 2; // a little margin on the right
    vector<string> wrapped = wrap_text(text, wrapWidth);
    string pad(indent, ' ');
    for (const auto& line : wrapped) {
        cout << pad << line << '\n';
    }
}

// ---- Run quiz on a given set of question indices ----
void run_quiz_on_indices(const vector<int>& initialIndices,
                         const vector<Question>& questions,
                         mt19937& gen) {
    if (initialIndices.empty()) {
        cout << "\n" << center_line("No questions selected.") << "\n\n";
        cout << center_line("Press ENTER to return to menu...");
        string tmp;
        getline(cin, tmp);
        return;
    }

    vector<int> current = initialIndices;

    while (!current.empty()) {
        shuffle(current.begin(), current.end(), gen);
        vector<int> wrong;

        int totalInRound = static_cast<int>(current.size());
        int remainingInRound = totalInRound;

        for (int idx : current) {
            clearScreen();

            const Question& q = questions[idx];

            cout << "\n\n";
            // show how many questions are left in THIS round
            {
                ostringstream prog;
                prog << "Questions left this round: "
                     << remainingInRound << "/" << totalInRound;
                cout << center_line(prog.str()) << "\n\n";
            }

            string sep(40, '=');
            cout << center_line(sep) << '\n';

            ostringstream title;
            title << "Question " << q.number;
            cout << center_line(title.str()) << '\n';

            cout << center_line(sep) << "\n\n";

            // Question text (centered, wrapped)
            print_centered_wrapped(q.text);

            // Blank line between question and choices
            cout << '\n';

            // Choices (left, slightly indented)
            for (const auto& choiceLine : q.choices) {
                print_left_wrapped(choiceLine);
            }

            cout << "\n";
            cout << center_line("Your answer (A/B/C/D): ");

            string userInput;
            getline(cin, userInput);

            while (userInput.empty()) {
                cout << center_line("Please enter A, B, C, or D: ");
                getline(cin, userInput);
            }

            char userAns = toupper(static_cast<unsigned char>(userInput[0]));

            if (userAns == q.answer) {
                cout << '\n' << center_line("CORRECT!") << '\n';
            } else {
                ostringstream msg;
                msg << "WRONG! Correct answer: " << q.answer;
                cout << '\n' << center_line(msg.str()) << '\n';
                wrong.push_back(idx);
            }

            cout << '\n' << center_line("Press ENTER to continue...");
            getline(cin, userInput); // pause

            remainingInRound--;
        }

        clearScreen();

        if (wrong.empty()) {
            cout << "\n\n" << center_line("Great job! You answered all selected questions correctly.") << "\n\n";
            cout << center_line("Press ENTER to return to menu...");
            string tmp;
            getline(cin, tmp);
            break;
        } else {
            // Show which question NUMBERS were wrong
            cout << "\n\n" << center_line("You got the following questions wrong:") << "\n\n";

            // Build a single line like: "14, 15, 16"
            ostringstream list;
            for (size_t i = 0; i < wrong.size(); ++i) {
                if (i > 0) list << ", ";
                list << questions[wrong[i]].number;
            }
            cout << center_line(list.str()) << "\n\n";

            cout << center_line("Press ENTER to retry these questions...");
            string tmp;
            getline(cin, tmp);

            current = wrong; // next round: only wrong questions
        }
    }
}

int main() {
    // ---- Load questions from file ----
    ifstream in("test.txt");
    if (!in) {
        cerr << "Error: could not open test.txt\n";
        return 1;
    }

    vector<Question> questions;
    unordered_map<int, int> indexByNumber; // maps question number -> index in questions

    regex questionRegex(R"(^\s*(\d+)\)\s*(.*\S)\s*)");  // "1) ... "
    regex choiceRegex(R"(^\s*([A-Z])\)\s+(.+))");       // "A) text..."
    regex answerRegex(R"(^\s*Answer:\s*([A-Z])\s*)");   // "Answer:  C"
    regex answerInlineRegex(R"(Answer:\s*([A-Z]))");    // Answer inside a line

    string line;
    while (getline(in, line)) {
        smatch qMatch;
        if (regex_match(line, qMatch, questionRegex)) {
            Question q;
            q.number = stoi(qMatch[1].str());
            q.text = qMatch[2].str();
            q.choices.clear();
            q.answer = '?';

            // Read following lines for choices and answer
            while (getline(in, line)) {
                smatch aMatch, cMatch;

                // Check if this line contains "Answer:" anywhere
                size_t pos = line.find("Answer:");
                if (pos != string::npos) {
                    // Part before "Answer:" might be a choice
                    string before = line.substr(0, pos);
                    string ansPart = line.substr(pos);

                    // If "before" looks like a choice (A) ...), keep it
                    if (regex_match(before, cMatch, choiceRegex)) {
                        q.choices.push_back(cMatch[0].str());
                    }

                    // Parse the answer from the part starting at "Answer:"
                    if (regex_match(ansPart, aMatch, answerRegex)) {
                        q.answer = aMatch[1].str()[0];
                    } else if (regex_search(ansPart, aMatch, answerInlineRegex)) {
                        q.answer = aMatch[1].str()[0];
                    }

                    // Done with this question
                    break;
                }

                // If not an answer line, maybe it's a normal choice line
                if (regex_match(line, cMatch, choiceRegex)) {
                    q.choices.push_back(cMatch[0].str());
                }
                // Other lines (Diff, AACSB, etc.) are ignored
            }

            if (q.answer == '?') {
                cerr << "Warning: No answer found for question " << q.number << "\n";
            }

            int idx = static_cast<int>(questions.size());
            questions.push_back(q);
            indexByNumber[q.number] = idx;
        }
    }

    in.close();

    if (questions.empty()) {
        cout << "No questions found in test.txt\n";
        return 0;
    }

    random_device rd;
    mt19937 gen(rd());

    // ---- Main menu loop ----
    while (true) {
        clearScreen();

        cout << "\n\n";
        cout << center_line("========================================") << "\n";
        cout << center_line("      Multiple Choice Practice App      ") << "\n";
        cout << center_line("========================================") << "\n\n";

        cout << center_line("1) Solve random questions (all)") << "\n";
        cout << center_line("2) Solve specified questions") << "\n";
        cout << center_line("Q) Quit") << "\n\n";

        cout << center_line("Select an option: ");

        string choiceLine;
        getline(cin, choiceLine);
        char choice = choiceLine.empty() ? '\0'
                                         : toupper(static_cast<unsigned char>(choiceLine[0]));

        if (choice == 'Q') {
            clearScreen();
            cout << "\n\n" << center_line("Goodbye, and good luck on your exam!") << "\n\n";
            break;
        } else if (choice == '1') {
            // Mode 1: solve all questions in random order
            vector<int> allIndices(questions.size());
            iota(allIndices.begin(), allIndices.end(), 0);
            run_quiz_on_indices(allIndices, questions, gen);
        } else if (choice == '2') {
            // Mode 2: solve specified questions
            clearScreen();
            cout << "\n\n";
            cout << center_line("Enter question numbers separated by spaces") << "\n";
            cout << center_line("Example: 1 3 5 7 10") << "\n\n";
            cout << center_line("Your input: ");

            string numsLine;
            getline(cin, numsLine);

            istringstream iss(numsLine);
            int qNum;
            vector<int> selectedIndices;
            while (iss >> qNum) {
                auto it = indexByNumber.find(qNum);
                if (it != indexByNumber.end()) {
                    selectedIndices.push_back(it->second);
                } else {
                    // ignore invalid numbers silently, or could print a message
                }
            }

            if (selectedIndices.empty()) {
                cout << "\n" << center_line("No valid question numbers entered.") << "\n\n";
                cout << center_line("Press ENTER to return to menu...");
                string tmp;
                getline(cin, tmp);
            } else {
                run_quiz_on_indices(selectedIndices, questions, gen);
            }
        } else {
            // Invalid choice
            cout << "\n" << center_line("Invalid choice. Press ENTER to try again...") << "\n";
            string tmp;
            getline(cin, tmp);
        }
    }

    return 0;
}
