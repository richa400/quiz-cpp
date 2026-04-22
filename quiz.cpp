#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <ctime>

using namespace std;

class Question {
private:
    string questionText;
    string options[4];
    char correctAnswer;

public:
    Question() {
        questionText = "";
        for (int i = 0; i < 4; i++) options[i] = "";
        correctAnswer = 'A';
    }

    Question(string q, string opt[4], char ans) {
        questionText = q;
        for (int i = 0; i < 4; i++) {
            options[i] = opt[i];
        }
        correctAnswer = ans;
    }

    void display() const {
        cout << "\n" << questionText << "\n";
        cout << "A) " << options[0] << "\n";
        cout << "B) " << options[1] << "\n";
        cout << "C) " << options[2] << "\n";
        cout << "D) " << options[3] << "\n";
    }

    bool checkAnswer(char userAns) const {
        return (toupper(userAns) == correctAnswer);
    }
};

class Quiz {
private:
    vector<Question> questions;
    int score;

public:
    Quiz() {
        score = 0;
    }

    bool loadQuestions(string filename) {
        ifstream file(filename);
        if (!file) {
            cout << "Error opening file!\n";
            return false;
        }

        string line;
        string q, opts[4];
        char ans;

        while (getline(file, line)) {
            if (line.substr(0, 2) == "Q:") {
                q = line.substr(2);

                for (int i = 0; i < 4; i++) {
                    getline(file, line);
                    opts[i] = line.substr(2);
                }

                getline(file, line);
                ans = line[4]; // ANS:X

                Question question(q, opts, ans);
                questions.push_back(question);
            }
        }

        file.close();
        return true;
    }

    void start() {
        cout << "\n===== QUIZ STARTED =====\n";

        for (int i = 0; i < questions.size(); i++) {
            questions[i].display();

            char answer;
            cout << "Your answer (A/B/C/D): ";
            cin >> answer;

            if (questions[i].checkAnswer(answer)) {
                cout << "Correct!\n";
                score++;
            } else {
                cout << "Wrong!\n";
            }
        }

        cout << "\n===== QUIZ FINISHED =====\n";
        cout << "Score: " << score << "/" << questions.size() << "\n";
    }
};

// ---------------- MAIN ----------------
int main() {
    Quiz q;

    if (q.loadQuestions("questions.txt")) {
        q.start();
    }

    return 0;
}