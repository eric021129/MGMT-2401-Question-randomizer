#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <utility>
#include <regex>
#include <algorithm>
#include <numeric>
#include <random>
#include <cctype>

using namespace std;

// Helper to trim trailing newline characters from block when printing (optional)
string rtrim_newlines(string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) {
        s.pop_back();
    }
    return s;
}

int main() {
    // 1. Open test.txt
    ifstream in("test.txt");
    if (!in) {
        cerr << "Error: could not open test.txt" << endl;
        return 1;
    }

    // 2. Parse questions and answers into two vectors
    vector<pair<int, string>> questions;  // {Q number, "question + choices"}
    vector<pair<int, char>> answers;      // {Q number, 'A'..'D'}

    regex questionRegex(R"(^\s*(\d+)\)\s*(.*\S)\s*)");  // e.g. "106) Which..."
    regex choiceRegex(R"(^\s*[A-Z]\)\s+.*)");           // e.g. "A) economic..."
    regex answerRegex(R"(^\s*Answer:\s*([A-Z])\s*)");   // e.g. "Answer:  C"

    string line;

    while (getline(in, line)) {
        smatch qMatch;
        // Detect start of a question like "106) ..."
        if (regex_match(line, qMatch, questionRegex)) {
            int qNum = stoi(qMatch[1].str());
            string qText = qMatch[2].str();   // text after "106)"

            // Build block: question line + its choices
            string block = qText + "\n";

            char correctAnswer = '?';

            // Read following lines for choices, then find "Answer:"
            while (getline(in, line)) {
                smatch aMatch;

                // If this is the answer line, parse the answer and stop
                if (regex_match(line, aMatch, answerRegex)) {
                    correctAnswer = aMatch[1].str()[0]; // 'A','B','C',...
                    break;
                }

                // If the line looks like a choice (A) .., B) .. etc), keep it
                if (regex_match(line, choiceRegex)) {
                    block += line + "\n";
                }
                // Otherwise ignore lines like "Diff:", "AACSB:", etc.
            }

            if (correctAnswer == '?') {
                cerr << "Warning: No answer found for question " << qNum << endl;
            }

            questions.push_back({qNum, block});
            answers.push_back({qNum, correctAnswer});
        }
    }

    in.close();

    if (questions.empty()) {
        cout << "No questions found in test.txt" << endl;
        return 0;
    }

    // 3. Quiz loop: ask questions in random order, repeat only wrong ones

    // Indices into questions/answers vectors
    vector<int> currentIndices(questions.size());
    iota(currentIndices.begin(), currentIndices.end(), 0);

    random_device rd;
    mt19937 gen(rd());

    while (!currentIndices.empty()) {
        shuffle(currentIndices.begin(), currentIndices.end(), gen);
        vector<int> wrongIndices;

        for (int idx : currentIndices) {
            int qNum = questions[idx].first;
            string qBlock = questions[idx].second;
            char correct = answers[idx].second;

            // Bold-looking separator line
            cout << "\n\n========================================\n";
            cout << "Question " << qNum << ":\n";

            cout << rtrim_newlines(qBlock) << "\n";

            cout << "Your answer (A/B/C/D): ";
            string userInput;
            getline(cin, userInput);

            // If userInput is empty, reprompt once
            while (userInput.empty()) {
                cout << "Please enter A, B, C, or D: ";
                getline(cin, userInput);
            }

            char userAns = toupper(static_cast<unsigned char>(userInput[0]));

            if (userAns == correct) {
                cout << "CORRECT!\n";
            } else {
                cout << "WRONG! Correct answer: " << correct << "\n";
                wrongIndices.push_back(idx);
            }
        }

        if (wrongIndices.empty()) {
            cout << "\nGreat job! You answered all questions correctly.\n";
            break;
        } else {
            cout << "\nYou got " << wrongIndices.size()
                 << " question(s) wrong. Let's try those again.\n";
            currentIndices = wrongIndices;  // next round: only wrong questions
        }
    }

    return 0;
}
