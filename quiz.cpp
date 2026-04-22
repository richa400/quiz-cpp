
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <string>
#include <algorithm>
#include <cstdlib>
#include <ctime>

using namespace std;
class Question {
private:
    string questionText;
    string options[4]; 
    char   correctAnswer;
    string category;
    string difficulty;

public:
    Question() : correctAnswer(' ') {
        options[0]=options[1]=options[2]=options[3]="";
    }

    Question(const string& q, const string opts[4],
             char ans, const string& cat, const string& diff)
        : questionText(q), correctAnswer(ans), category(cat), difficulty(diff)
    {
        for (int i = 0; i < 4; i++)
            options[i] = opts[i];
    }


    string getQuestion()   const { return questionText;   }
    string getOption(int i) const { return options[i];     }
    char   getAnswer()     const { return correctAnswer;   }
    string getCategory()   const { return category;        }
    string getDifficulty() const { return difficulty;      }

    void display(int number) const {
        cout << "\nQ" << number << ". " << questionText << "\n";
        char label = 'A';
        for (int i = 0; i < 4; i++) {
            cout << "   " << label++ << ") " << options[i] << "\n";
        }
    }

    bool checkAnswer(char userAns) const {
        return (toupper(userAns) == toupper(correctAnswer));
    }
};
class QuestionManager {
private:
    map<string, map<string, vector<Question>>> questionBank;
    static string trim(const string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == string::npos) return "";
        size_t end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }

public:

    bool loadFromFile(const string& filename) {
        ifstream file(filename.c_str());
        if (!file.is_open()) {
            cerr << "[ERROR] Cannot open \"" << filename << "\"\n";
            cerr << "        Make sure questions.txt is in the same folder.\n";
            return false;
        }

        string currentCategory = "";
        string currentDifficulty = "";
        string line;


        string  qText  = "";
        string  opts[4] = {"","","",""};
        char    ans    = ' ';
        int     optIdx = 0;   

        auto saveQuestion = [&]() {
            if (!qText.empty() && ans != ' ' &&
                !currentCategory.empty() && !currentDifficulty.empty()) {
                Question q(qText, opts, ans, currentCategory, currentDifficulty);
                questionBank[currentCategory][currentDifficulty].push_back(q);
                // reset
                qText = "";
                opts[0]=opts[1]=opts[2]=opts[3]="";
                ans = ' ';
                optIdx = 0;
            }
        };

        while (getline(file, line)) {
            line = trim(line);
            if (line.empty()) continue;

            if (line.substr(0,9) == "CATEGORY:") {
                saveQuestion();
                currentCategory = trim(line.substr(9));
                currentDifficulty = "";
            }
            else if (line.substr(0,11) == "DIFFICULTY:") {
                saveQuestion();
                currentDifficulty = trim(line.substr(11));
                optIdx = 0;
            }
            else if (line.substr(0,2) == "Q:") {
                saveQuestion();
                qText  = trim(line.substr(2));
                optIdx = 0;
            }
            else if (line.size() >= 2 && line[1] == ':' &&
                     (line[0]=='A'||line[0]=='B'||line[0]=='C'||line[0]=='D')) {
                int idx = line[0] - 'A';
                opts[idx] = trim(line.substr(2));
            }
            else if (line.substr(0,4) == "ANS:") {
                ans = toupper(trim(line.substr(4))[0]);
            }
        }
        saveQuestion();
        file.close();
        return true;
    }

    vector<Question> getQuestions(const string& category,
                                  const string& difficulty,
                                  int count) {
        vector<Question> result;
        if (questionBank.count(category) &&
            questionBank[category].count(difficulty)) {
            result = questionBank[category][difficulty];
            for (int i = (int)result.size()-1; i > 0; i--) {
                int j = rand() % (i + 1);
                swap(result[i], result[j]);
            }
            if ((int)result.size() > count)
                result.resize(count);
        }
        return result;
    }

    vector<string> getCategories() const {
        vector<string> cats;
        for (auto it = questionBank.begin(); it != questionBank.end(); ++it)
            cats.push_back(it->first);
        return cats;
    }

    int totalLoaded() const {
        int total = 0;
        for (auto& cat : questionBank)
            for (auto& diff : cat.second)
                total += (int)diff.second.size();
        return total;
    }
};
class Quiz {
private:
    QuestionManager& manager;
    int totalScore;
    int totalQuestions;

    // Separator line
    void separator(char c = '-', int len = 55) const {
        cout << string(len, c) << "\n";
    }

    // Colour helpers (ANSI – most terminals support these)
    void printGreen(const string& s) const { cout << "\033[32m" << s << "\033[0m"; }
    void printRed  (const string& s) const { cout << "\033[31m" << s << "\033[0m"; }
    void printCyan (const string& s) const { cout << "\033[36m" << s << "\033[0m"; }
    void printYellow(const string& s) const { cout << "\033[33m" << s << "\033[0m"; }

    int runSection(const vector<Question>& questions,
                   const string& diffLabel) {
        if (questions.empty()) {
            cout << "  [No questions loaded for " << diffLabel << "]\n";
            return 0;
        }

        separator('=');
        printCyan("  >> " + diffLabel + " Questions <<\n");
        separator('=');

        int sectionScore = 0;
        for (int i = 0; i < (int)questions.size(); i++) {
            questions[i].display(i + 1);

            char userAns = ' ';
            bool validInput = false;
            while (!validInput) {
                cout << "  Your answer (A/B/C/D): ";
                string input;
                cin >> input;
                if (!input.empty()) {
                    userAns = toupper(input[0]);
                    if (userAns=='A'||userAns=='B'||userAns=='C'||userAns=='D')
                        validInput = true;
                }
                if (!validInput)
                    cout << "  [Invalid] Please enter A, B, C, or D.\n";
            }

            if (questions[i].checkAnswer(userAns)) {
                printGreen("  ✔  Correct!\n");
                sectionScore++;
            } else {
                printRed("  ✘  Wrong! ");
                cout << "Correct answer: " << questions[i].getAnswer() << "\n";
            }
        }

        cout << "\n  Section score: " << sectionScore
             << " / " << questions.size() << "\n";
        return sectionScore;
    }


    void displayScoreBar(int score, int total) const {
        int filled = (total > 0) ? (score * 20 / total) : 0;
        cout << "  [";
        for (int i = 0; i < 20; i++)
            cout << (i < filled ? '#' : '-');
        cout << "] " << score << "/" << total << "\n";
    }

public:
    Quiz(QuestionManager& mgr) : manager(mgr), totalScore(0), totalQuestions(0) {}

    void showBanner() const {
        cout << "\n";
        separator('*');
        cout << "*          WELCOME TO THE QUIZ GAME                  *\n";
        cout << "*     Categories: Tech | Physics | Biology            *\n";
        cout << "*                 Chemistry | Maths                   *\n";
        separator('*');
        cout << "\n";
    }


    string chooseCategory() const {
        vector<string> cats = manager.getCategories();
        cout << "\n  Choose a category:\n";
        for (int i = 0; i < (int)cats.size(); i++)
            cout << "  " << (i+1) << ". " << cats[i] << "\n";
        cout << "  0. All categories\n";

        int choice = -1;
        while (choice < 0 || choice > (int)cats.size()) {
            cout << "  Enter number: ";
            cin >> choice;
            if (cin.fail()) { cin.clear(); cin.ignore(1000,'\n'); choice = -1; }
        }
        if (choice == 0) return "ALL";
        return cats[choice - 1];
    }

    void playCategory(const string& cat) {
        vector<string> diffs = {"Easy", "Medium", "Hard"};
        int catScore = 0;
        int catTotal = 0;

        separator('=', 55);
        printYellow("  CATEGORY: " + cat + "\n");
        separator('=', 55);

        for (const string& diff : diffs) {
            vector<Question> qs = manager.getQuestions(cat, diff, 10);
            catTotal += (int)qs.size();
            catScore += runSection(qs, diff);
        }

        separator();
        cout << "  Category Total: " << catScore << " / " << catTotal << "\n";
        displayScoreBar(catScore, catTotal);

        totalScore     += catScore;
        totalQuestions += catTotal;
    }

    void start() {
        showBanner();

        bool playing = true;
        while (playing) {
            totalScore     = 0;
            totalQuestions = 0;

            string chosen = chooseCategory();

            if (chosen == "ALL") {
                vector<string> cats = manager.getCategories();
                for (const string& c : cats)
                    playCategory(c);
            } else {
                playCategory(chosen);
            }

            separator('*');
            cout << "\n  *** GAME OVER ***\n\n";
            cout << "  Final Score: " << totalScore
                 << " / " << totalQuestions << "\n";
            displayScoreBar(totalScore, totalQuestions);

            double pct = (totalQuestions > 0)
                         ? (100.0 * totalScore / totalQuestions) : 0.0;
            cout << "  Percentage:  " << (int)pct << "%\n\n";

            if      (pct >= 80) printGreen("  Excellent! Outstanding performance!\n");
            else if (pct >= 60) printYellow("  Good job! Keep practising!\n");
            else                printRed("  Keep studying – you can do better!\n");

            separator('*');

            // Play again?
            cout << "\n  Play again? (Y/N): ";
            char again; cin >> again;
            playing = (toupper(again) == 'Y');
        }

        cout << "\n  Thanks for playing! Goodbye!\n\n";
    }
};

int main() {
    srand((unsigned int)time(0));

    QuestionManager manager;
    if (!manager.loadFromFile("questions.txt"))
        return 1;

    cout << "  [" << manager.totalLoaded() << " questions loaded]\n";

    Quiz game(manager);
    game.start();

    return 0;
}