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

using namespace std;

// Adjust to your terminal width
const int TERM_WIDTH = 80;

// ---- Data structure for a question ----
struct Question {
    int number;
    string text;              // question text (without "1)")
    vector<string> choices;   // lines like "A) ...", "B) ...", etc.
    char answer;              // 'A'..'D'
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

int main() {
    ifstream in("test.txt");
    if (!in) {
        cerr << "Error: could not open test.txt\n";
        return 1;
    }

    vector<Question> questions;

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

            questions.push_back(q);
        }
    }

    in.close();

    if (questions.empty()) {
        cout << "No questions found in test.txt\n";
        return 0;
    }

    int totalQuestions = static_cast<int>(questions.size());
    vector<bool> solved(totalQuestions, false);
    int solvedCount = 0;

    // indices into questions vector
    vector<int> currentIndices(totalQuestions);
    iota(currentIndices.begin(), currentIndices.end(), 0);

    random_device rd;
    mt19937 gen(rd());

    while (!currentIndices.empty()) {
        shuffle(currentIndices.begin(), currentIndices.end(), gen);
        vector<int> wrongIndices;

        // number of questions left in this round
        int remainingInRound = static_cast<int>(currentIndices.size());

        for (int idx : currentIndices) {
            clearScreen();

            Question& q = questions[idx];

            cout << "\n\n";
            // show how many questions are left (including current one)
            string progress = "Questions left: " + to_string(remainingInRound) +
                              "/" + to_string(totalQuestions);
            cout << center_line(progress) << "\n\n";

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
                if (!solved[idx]) {
                    solved[idx] = true;
                    solvedCount++;
                }
                cout << '\n' << center_line("CORRECT!") << '\n';
            } else {
                ostringstream msg;
                msg << "WRONG! Correct answer: " << q.answer;
                cout << '\n' << center_line(msg.str()) << '\n';
                wrongIndices.push_back(idx);
            }

            cout << '\n' << center_line("Press ENTER to continue...");
            getline(cin, userInput); // pause

            // one question just finished, so one fewer left in this round
            remainingInRound--;
        }

        if (wrongIndices.empty()) {
            clearScreen();
            cout << "\n\n" << center_line("Great job! You answered all questions correctly.") << "\n\n";
            break;
        } else {
            clearScreen();
            ostringstream msg;
            msg << "You got " << wrongIndices.size()
                << " question(s) wrong. Let's try those again.";
            cout << "\n\n" << center_line(msg.str()) << "\n\n";

            cout << center_line("Press ENTER to redo only the wrong questions...");
            string dummy;
            getline(cin, dummy);

            currentIndices = wrongIndices;  // next round: only wrong ones
        }
    }

    return 0;
}
