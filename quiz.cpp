#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cstdlib>
#include <ctime>

// ==================== Question Class Hierarchy ====================
class Question {
protected:
    std::string questionText;
public:
    Question(const std::string &text) : questionText(text) {}
    virtual void displayQuestion() const = 0;
    virtual bool checkAnswer(int answer) const = 0;
    virtual int getOptionCount() const = 0;
    virtual std::string getCategory() const { return ""; }
    virtual std::string getDifficulty() const { return ""; }
    virtual ~Question() = default;
};

class MCQQuestion : public Question {
private:
    std::string category;
    std::string difficulty;
    std::vector<std::string> options;
    int correctAnswer; // 1-based index (1=A, 2=B, 3=C, 4=D)
public:
    MCQQuestion(const std::string &cat, const std::string &diff, const std::string &text,
                const std::vector<std::string> &opts, int answer)
        : Question(text), category(cat), difficulty(diff), options(opts), correctAnswer(answer) {}
    
    void displayQuestion() const override {
        std::cout << questionText << std::endl;
        for (size_t i = 0; i < options.size(); i++) {
            std::cout << i + 1 << ". " << options[i] << std::endl;
        }
    }
    
    bool checkAnswer(int answer) const override {
        return answer == correctAnswer;
    }
    
    int getOptionCount() const override {
        return options.size();
    }
    
    std::string getCategory() const override { return category; }
    std::string getDifficulty() const override { return difficulty; }
};

// ==================== HashTable Class ====================
class HashTable {
private:
    std::map<std::string, std::vector<Question*>> table;
    
    std::string makeKey(const std::string &category, const std::string &difficulty) const {
        return category + "|" + difficulty;
    }
    
public:
    void addQuestion(Question* q) {
        std::string key = makeKey(q->getCategory(), q->getDifficulty());
        table[key].push_back(q);
    }
    
    std::vector<Question*>& getQuestions(const std::string &category, const std::string &difficulty) {
        std::string key = makeKey(category, difficulty);
        return table[key];
    }
    
    // Get all questions regardless of category/difficulty
    std::vector<Question*> getAllQuestions() {
        std::vector<Question*> allQuestions;
        for (auto &pair : table) {
            for (auto q : pair.second) {
                allQuestions.push_back(q);
            }
        }
        return allQuestions;
    }
    
    // Get questions by category only (all difficulties)
    std::vector<Question*> getQuestionsByCategory(const std::string &category) {
        std::vector<Question*> result;
        for (auto &pair : table) {
            if (pair.first.find(category) == 0) {
                for (auto q : pair.second) {
                    result.push_back(q);
                }
            }
        }
        return result;
    }
    
    // Get questions by difficulty only (all categories)
    std::vector<Question*> getQuestionsByDifficulty(const std::string &difficulty) {
        std::vector<Question*> result;
        for (auto &pair : table) {
            if (pair.first.find(difficulty) != std::string::npos) {
                for (auto q : pair.second) {
                    result.push_back(q);
                }
            }
        }
        return result;
    }
    
    ~HashTable() {
        for (auto &pair : table) {
            for (auto q : pair.second) {
                delete q;
            }
        }
    }
};

// ==================== Quiz Class ====================
class Quiz {
private:
    HashTable hashTable;
    int score;
    
public:
    Quiz() : score(0) {}
    
    bool loadQuestionsFromFile(const std::string &filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            return false;
        }
        
        std::string line;
        std::string category, difficulty, questionText;
        std::vector<std::string> options(4);
        int correctAnswer;
        
        while (std::getline(file, line)) {
            // Trim whitespace
            line.erase(0, line.find_first_not_of(" \t\r\n"));
            line.erase(line.find_last_not_of(" \t\r\n") + 1);
            
            if (line.empty()) continue;
            
            if (line.find("Category:") == 0) {
                category = line.substr(9);
            }
            else if (line.find("Difficulty:") == 0) {
                difficulty = line.substr(11);
            }
            else if (line.find("Question:") == 0) {
                questionText = line.substr(9);
            }
            else if (line.find("A:") == 0) {
                options[0] = line.substr(2);
            }
            else if (line.find("B:") == 0) {
                options[1] = line.substr(2);
            }
            else if (line.find("C:") == 0) {
                options[2] = line.substr(2);
            }
            else if (line.find("D:") == 0) {
                options[3] = line.substr(2);
            }
            else if (line.find("Correct:") == 0) {
                char c = line[8];
                if (c >= 'A' && c <= 'D') {
                    correctAnswer = c - 'A' + 1;
                } else {
                    continue;
                }
                
                // Create and add the question
                hashTable.addQuestion(new MCQQuestion(category, difficulty, questionText, options, correctAnswer));
            }
        }
        
        file.close();
        return true;
    }
    
    void startQuiz(int numQuestions, const std::string &category, const std::string &difficulty) {
        std::vector<Question*> questions;
        
        // Select questions based on filters
        if (category == "All" && difficulty == "All") {
            questions = hashTable.getAllQuestions();
        }
        else if (category == "All") {
            questions = hashTable.getQuestionsByDifficulty(difficulty);
        }
        else if (difficulty == "All") {
            questions = hashTable.getQuestionsByCategory(category);
        }
        else {
            questions = hashTable.getQuestions(category, difficulty);
        }
        
        if (questions.empty()) {
            std::cout << "\nNo questions found for the selected category and difficulty.\n";
            std::cout << "Please try different options.\n";
            return;
        }
        
        // Shuffle questions
        std::srand(std::time(0));
        std::random_shuffle(questions.begin(), questions.end());
        
        // Limit to requested number
        int total = std::min(numQuestions, (int)questions.size());
        
        score = 0;
        int answer;
        
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "QUIZ STARTED - " << total << " Questions" << std::endl;
        std::cout << std::string(50, '=') << std::endl;
        
        for (int i = 0; i < total; i++) {
            std::cout << "\nQuestion " << i + 1 << " of " << total << ":" << std::endl;
            std::cout << "Category: " << questions[i]->getCategory() 
                      << " | Difficulty: " << questions[i]->getDifficulty() << std::endl;
            std::cout << std::string(50, '-') << std::endl;
            questions[i]->displayQuestion();
            
            std::cout << "\nYour answer (1-" << questions[i]->getOptionCount() << "): ";
            std::cin >> answer;
            
            // Validate input
            while (std::cin.fail() || answer < 1 || answer > questions[i]->getOptionCount()) {
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                std::cout << "Invalid choice. Please enter a number between 1 and " 
                         << questions[i]->getOptionCount() << ": ";
                std::cin >> answer;
            }
            
            if (questions[i]->checkAnswer(answer)) {
                std::cout << "✓ Correct!\n";
                score++;
            } else {
                std::cout << "✗ Wrong.\n";
            }
        }
        
        // Display final results
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "QUIZ COMPLETED!" << std::endl;
        std::cout << std::string(50, '=') << std::endl;
        std::cout << "Your Score: " << score << "/" << total << std::endl;
        
        double percentage = (double)score / total * 100;
        std::cout << "Percentage: " << percentage << "%" << std::endl;
        
        if (percentage >= 90) {
            std::cout << "Grade: Excellent! 🌟" << std::endl;
        } else if (percentage >= 70) {
            std::cout << "Grade: Good! 👍" << std::endl;
        } else if (percentage >= 50) {
            std::cout << "Grade: Average. Keep practicing! 📚" << std::endl;
        } else {
            std::cout << "Grade: Need improvement. Study harder! 💪" << std::endl;
        }
        std::cout << std::string(50, '=') << std::endl;
    }
};

// ==================== Main Function ====================
int main() {
    Quiz quiz;
    
    std::cout << std::string(50, '=') << std::endl;
    std::cout << "       WELCOME TO THE QUIZ APPLICATION" << std::endl;
    std::cout << std::string(50, '=') << std::endl;
    
    // Load questions from file
    if (!quiz.loadQuestionsFromFile("questions.txt")) {
        std::cerr << "\nError: Failed to load 'questions.txt'" << std::endl;
        std::cerr << "Please make sure the file exists in the same directory." << std::endl;
        return 1;
    }
    
    std::cout << "\nQuestions loaded successfully!" << std::endl;
    
    std::string category, difficulty;
    int numQuestions;
    
    std::cout << "\nAvailable Categories: Tech, Chemistry, Physics, Biology, Maths, All" << std::endl;
    std::cout << "Enter category: ";
    std::getline(std::cin, category);
    
    std::cout << "\nAvailable Difficulties: Easy, Medium, Hard, All" << std::endl;
    std::cout << "Enter difficulty: ";
    std::getline(std::cin, difficulty);
    
    std::cout << "\nHow many questions do you want? ";
    std::cin >> numQuestions;
    
    // Validate number of questions
    while (std::cin.fail() || numQuestions <= 0) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout << "Invalid number. Please enter a positive integer: ";
        std::cin >> numQuestions;
    }
    
    quiz.startQuiz(numQuestions, category, difficulty);
    
    return 0;
}
