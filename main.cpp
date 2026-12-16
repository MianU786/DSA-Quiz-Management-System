/*
 * ============================================================
 *            QUIZ MANAGEMENT SYSTEM  (DSA Project)
 * ============================================================
 *  Data structures & algorithms used (all written by hand):
 *
 *   1. Singly Linked List : Question bank (add, delete, display)
 *   2. Queue (linked)     : Questions are queued up for a quiz
 *   3. Stack (array)      : Stores wrong answers for review (LIFO)
 *                           and supports "undo last added question"
 *   4. Arrays             : Options of each question, student
 *                           results / leaderboard
 *   5. Linear Search      : Search question by ID / keyword
 *   6. Binary Search      : Search student result by roll number
 *   7. Sorting            : Bubble Sort  -> leaderboard by score
 *                           Insertion Sort -> results by roll no.
 *   8. Shuffling          : Fisher-Yates on an array (random quiz)
 *
 * ============================================================
 */

#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <limits>

using namespace std;

const int NUM_OPTIONS  = 4;    // every question has 4 options (array)
const int MAX_STUDENTS = 100;  // size of results array
const int MAX_STACK    = 100;  // size of stack array

// ------------------------------------------------------------
//  Helper input functions (safe input, no crash on bad input)
// ------------------------------------------------------------
int readInt(const string &prompt, int minVal, int maxVal) {
    int x;
    while (true) {
        cout << prompt;
        if (cin >> x && x >= minVal && x <= maxVal) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return x;
        }
        if (cin.eof()) exit(0);
        cout << "  Invalid input. Enter a number between "
             << minVal << " and " << maxVal << ".\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string readLine(const string &prompt) {
    string s;
    while (true) {
        cout << prompt;
        if (!getline(cin, s)) exit(0);
        if (!s.empty()) return s;
        cout << "  Input cannot be empty.\n";
    }
}

string toLower(string s) {
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] = s[i] - 'A' + 'a';
    return s;
}

void line() { cout << "------------------------------------------------------------\n"; }

// ============================================================
//  1. QUESTION  (node of the linked list)
// ============================================================
struct Question {
    int id;
    string text;
    string options[NUM_OPTIONS];   // ARRAY of options
    int correct;                   // 1..4
    string category;
    Question *next;                // pointer to next node

    Question() : id(0), correct(1), next(NULL) {}
};

// ============================================================
//  2. STACK  (array based) - stores Question pointers
// ============================================================
class Stack {
    Question *arr[MAX_STACK];
    int top;
public:
    Stack() : top(-1) {}
    bool isEmpty() const { return top == -1; }
    bool isFull()  const { return top == MAX_STACK - 1; }

    void push(Question *q) {
        if (isFull()) { cout << "  Stack overflow!\n"; return; }
        arr[++top] = q;
    }
    Question *pop() {
        if (isEmpty()) return NULL;
        return arr[top--];
    }
    Question *peek() const { return isEmpty() ? NULL : arr[top]; }
    void clear() { top = -1; }
};

// Simple int stack for "undo add question"
class IntStack {
    int arr[MAX_STACK];
    int top;
public:
    IntStack() : top(-1) {}
    bool isEmpty() const { return top == -1; }
    void push(int v) { if (top < MAX_STACK - 1) arr[++top] = v; }
    int pop() { return isEmpty() ? -1 : arr[top--]; }
};

// ============================================================
//  3. QUEUE  (linked list based) - holds questions of a quiz
// ============================================================
class Queue {
    struct QNode {
        Question *data;
        QNode *next;
        QNode(Question *q) : data(q), next(NULL) {}
    };
    QNode *front, *rear;
    int count;
public:
    Queue() : front(NULL), rear(NULL), count(0) {}
    ~Queue() { clear(); }

    bool isEmpty() const { return front == NULL; }
    int size() const { return count; }

    void enqueue(Question *q) {
        QNode *n = new QNode(q);
        if (rear == NULL) front = rear = n;
        else { rear->next = n; rear = n; }
        count++;
    }
    Question *dequeue() {
        if (isEmpty()) return NULL;
        QNode *temp = front;
        Question *q = temp->data;
        front = front->next;
        if (front == NULL) rear = NULL;
        delete temp;
        count--;
        return q;
    }
    void clear() { while (!isEmpty()) dequeue(); }
};

// ============================================================
//  4. QUESTION BANK  (singly linked list)
// ============================================================
class QuestionBank {
    Question *head;
    int count;
    int nextId;
    IntStack undoStack;   // IDs of recently added questions

public:
    QuestionBank() : head(NULL), count(0), nextId(1) {}
    ~QuestionBank() {
        while (head) { Question *t = head; head = head->next; delete t; }
    }

    int size() const { return count; }
    Question *getHead() const { return head; }

    // Insert at end of linked list
    int addQuestion(const string &text, const string opts[], int correct,
                    const string &category, bool recordUndo = true) {
        Question *q = new Question();
        q->id = nextId++;
        q->text = text;
        for (int i = 0; i < NUM_OPTIONS; i++) q->options[i] = opts[i];
        q->correct = correct;
        q->category = category;

        if (head == NULL) head = q;
        else {
            Question *cur = head;
            while (cur->next) cur = cur->next;
            cur->next = q;
        }
        count++;
        if (recordUndo) undoStack.push(q->id);
        return q->id;
    }

    // Delete node by ID
    bool deleteQuestion(int id) {
        Question *cur = head, *prev = NULL;
        while (cur && cur->id != id) { prev = cur; cur = cur->next; }
        if (!cur) return false;
        if (prev == NULL) head = cur->next;
        else prev->next = cur->next;
        delete cur;
        count--;
        return true;
    }

    // Undo last added question using the stack
    void undoLastAdd() {
        while (!undoStack.isEmpty()) {
            int id = undoStack.pop();
            if (deleteQuestion(id)) {          // might already be deleted
                cout << "  Undo successful: question #" << id << " removed.\n";
                return;
            }
        }
        cout << "  Nothing to undo.\n";
    }

    // LINEAR SEARCH by ID
    Question *searchById(int id) const {
        Question *cur = head;
        while (cur) {
            if (cur->id == id) return cur;
            cur = cur->next;
        }
        return NULL;
    }

    // LINEAR SEARCH by keyword (case-insensitive) in text, options or category
    int searchByKeyword(const string &key) const {
        string k = toLower(key);
        int found = 0;
        for (Question *cur = head; cur; cur = cur->next) {
            bool match = toLower(cur->text).find(k) != string::npos ||
                         toLower(cur->category).find(k) != string::npos;
            for (int i = 0; i < NUM_OPTIONS && !match; i++)
                if (toLower(cur->options[i]).find(k) != string::npos) match = true;
            if (match) {
                printQuestion(cur, true);
                found++;
            }
        }
        return found;
    }

    static void printQuestion(const Question *q, bool showAnswer) {
        cout << "  [#" << q->id << "] (" << q->category << ") " << q->text << "\n";
        for (int i = 0; i < NUM_OPTIONS; i++)
            cout << "       " << (i + 1) << ". " << q->options[i] << "\n";
        if (showAnswer)
            cout << "       Correct answer: " << q->correct << "\n";
    }

    void displayAll() const {
        if (!head) { cout << "  Question bank is empty.\n"; return; }
        cout << "  Total questions: " << count << "\n";
        line();
        for (Question *cur = head; cur; cur = cur->next) {
            printQuestion(cur, true);
            line();
        }
    }

    // Copy node pointers into an ARRAY (optionally filtered by category)
    int toArray(Question *arr[], int maxSize, const string &category) const {
        int n = 0;
        string cat = toLower(category);
        for (Question *cur = head; cur && n < maxSize; cur = cur->next)
            if (cat == "all" || toLower(cur->category) == cat) arr[n++] = cur;
        return n;
    }
};

// ============================================================
//  5. STUDENT RESULTS  (array + sorting + binary search)
// ============================================================
struct Result {
    int roll;
    string name;
    int score;
    int total;
};

class ResultManager {
    Result results[MAX_STUDENTS];   // ARRAY of results
    int n;

public:
    ResultManager() : n(0) {}
    int size() const { return n; }

    void addResult(int roll, const string &name, int score, int total) {
        // if the roll already exists, update it (keep best score)
        for (int i = 0; i < n; i++) {
            if (results[i].roll == roll) {
                results[i].name = name;
                if (score * results[i].total > results[i].score * total) {
                    results[i].score = score;
                    results[i].total = total;
                }
                return;
            }
        }
        if (n == MAX_STUDENTS) { cout << "  Result list full!\n"; return; }
        results[n].roll = roll;
        results[n].name = name;
        results[n].score = score;
        results[n].total = total;
        n++;
    }

    static double percent(const Result &r) {
        return r.total == 0 ? 0.0 : (100.0 * r.score / r.total);
    }

    // BUBBLE SORT: descending order of percentage (leaderboard)
    void bubbleSortByScore() {
        for (int i = 0; i < n - 1; i++) {
            bool swapped = false;
            for (int j = 0; j < n - 1 - i; j++) {
                if (percent(results[j]) < percent(results[j + 1])) {
                    Result t = results[j];
                    results[j] = results[j + 1];
                    results[j + 1] = t;
                    swapped = true;
                }
            }
            if (!swapped) break;   // already sorted
        }
    }

    // INSERTION SORT: ascending order of roll number
    void insertionSortByRoll() {
        for (int i = 1; i < n; i++) {
            Result key = results[i];
            int j = i - 1;
            while (j >= 0 && results[j].roll > key.roll) {
                results[j + 1] = results[j];
                j--;
            }
            results[j + 1] = key;
        }
    }

    // BINARY SEARCH by roll number (array must be sorted by roll)
    int binarySearchByRoll(int roll) {
        insertionSortByRoll();
        int low = 0, high = n - 1, steps = 0;
        while (low <= high) {
            steps++;
            int mid = low + (high - low) / 2;
            if (results[mid].roll == roll) {
                cout << "  (found in " << steps << " step(s) using binary search)\n";
                return mid;
            }
            if (results[mid].roll < roll) low = mid + 1;
            else high = mid - 1;
        }
        return -1;
    }

    void printRow(int rank, const Result &r) const {
        cout << "  " << rank << ".\tRoll: " << r.roll << "\t" << r.name
             << "\tScore: " << r.score << "/" << r.total
             << "  (" << (int)(percent(r) + 0.5) << "%)\n";
    }

    void showLeaderboard() {
        if (n == 0) { cout << "  No results yet.\n"; return; }
        bubbleSortByScore();
        cout << "  ===== LEADERBOARD (Bubble Sort by score) =====\n";
        for (int i = 0; i < n; i++) printRow(i + 1, results[i]);
    }

    void showByRoll() {
        if (n == 0) { cout << "  No results yet.\n"; return; }
        insertionSortByRoll();
        cout << "  ===== RESULTS (Insertion Sort by roll no.) =====\n";
        for (int i = 0; i < n; i++) printRow(i + 1, results[i]);
    }

    void searchStudent(int roll) {
        if (n == 0) { cout << "  No results yet.\n"; return; }
        int idx = binarySearchByRoll(roll);
        if (idx == -1) cout << "  No student with roll number " << roll << ".\n";
        else printRow(1, results[idx]);
    }

    void showStatistics() const {
        if (n == 0) { cout << "  No results yet.\n"; return; }
        double sum = 0, hi = percent(results[0]), lo = percent(results[0]);
        for (int i = 0; i < n; i++) {
            double p = percent(results[i]);
            sum += p;
            if (p > hi) hi = p;
            if (p < lo) lo = p;
        }
        cout << "  Students attempted : " << n << "\n";
        cout << "  Average percentage : " << (int)(sum / n + 0.5) << "%\n";
        cout << "  Highest percentage : " << (int)(hi + 0.5) << "%\n";
        cout << "  Lowest percentage  : " << (int)(lo + 0.5) << "%\n";
    }
};

// ============================================================
//  6. QUIZ ENGINE  (uses Array -> shuffle -> Queue -> Stack)
// ============================================================
void shuffleArray(Question *arr[], int n) {           // Fisher-Yates
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        Question *t = arr[i]; arr[i] = arr[j]; arr[j] = t;
    }
}

void takeQuiz(QuestionBank &bank, ResultManager &rm) {
    if (bank.size() == 0) { cout << "  No questions available.\n"; return; }

    int roll = readInt("  Enter your roll number: ", 1, 1000000);
    string name = readLine("  Enter your name: ");
    string cat = readLine("  Category (e.g. DSA, C++, General) or 'all': ");

    // Linked list -> Array
    Question *arr[500];
    int available = bank.toArray(arr, 500, cat);
    if (available == 0) { cout << "  No questions in that category.\n"; return; }

    int num = readInt("  How many questions? (1-" + to_string(available) + "): ",
                      1, available);

    // Shuffle array, then put the first 'num' into the QUEUE
    shuffleArray(arr, available);
    Queue quiz;
    for (int i = 0; i < num; i++) quiz.enqueue(arr[i]);

    Stack wrong;     // wrong answers go on the STACK
    int score = 0, qNo = 1;
    int total = quiz.size();

    line();
    while (!quiz.isEmpty()) {
        Question *q = quiz.dequeue();                 // FIFO order
        cout << "  Q" << qNo++ << " of " << total << ": " << q->text << "\n";
        for (int i = 0; i < NUM_OPTIONS; i++)
            cout << "     " << (i + 1) << ". " << q->options[i] << "\n";
        int ans = readInt("  Your answer (1-4): ", 1, 4);
        if (ans == q->correct) { cout << "  Correct!\n"; score++; }
        else {
            cout << "  Wrong! Correct answer: " << q->correct
                 << ". " << q->options[q->correct - 1] << "\n";
            wrong.push(q);
        }
        line();
    }

    cout << "  Quiz finished, " << name << "! Score: " << score << "/" << total
         << " (" << (int)(100.0 * score / total + 0.5) << "%)\n";
    rm.addResult(roll, name, score, total);

    if (!wrong.isEmpty()) {
        int r = readInt("  Review wrong answers? (1 = Yes, 0 = No): ", 0, 1);
        if (r == 1) {
            cout << "  --- Review (most recent mistake first, from stack) ---\n";
            while (!wrong.isEmpty()) {
                Question *q = wrong.pop();
                QuestionBank::printQuestion(q, true);
                line();
            }
        }
    }
}

// ============================================================
//  7. ADMIN FUNCTIONS
// ============================================================
void addQuestionMenu(QuestionBank &bank) {
    string text = readLine("  Question text: ");
    string opts[NUM_OPTIONS];
    for (int i = 0; i < NUM_OPTIONS; i++)
        opts[i] = readLine("  Option " + to_string(i + 1) + ": ");
    int correct = readInt("  Correct option (1-4): ", 1, 4);
    string cat = readLine("  Category: ");
    int id = bank.addQuestion(text, opts, correct, cat);
    cout << "  Question added with ID #" << id << ".\n";
}

void loadSampleQuestions(QuestionBank &bank) {
    struct S { const char *t, *a, *b, *c, *d; int ans; const char *cat; };
    S data[] = {
        {"Which data structure follows FIFO?", "Stack", "Queue", "Tree", "Graph", 2, "DSA"},
        {"Which data structure follows LIFO?", "Queue", "Array", "Stack", "Linked List", 3, "DSA"},
        {"Time complexity of binary search?", "O(n)", "O(log n)", "O(n log n)", "O(1)", 2, "DSA"},
        {"Worst-case time complexity of bubble sort?", "O(n)", "O(log n)", "O(n^2)", "O(n log n)", 3, "DSA"},
        {"Binary search requires the array to be:", "Sorted", "Unsorted", "Circular", "Empty", 1, "DSA"},
        {"In a singly linked list, each node stores data and:", "Two pointers", "Pointer to next node", "Index", "Nothing", 2, "DSA"},
        {"Accessing an array element by index takes:", "O(1)", "O(n)", "O(log n)", "O(n^2)", 1, "DSA"},
        {"Which operator is used to access members via a pointer in C++?", ".", "::", "->", "&", 3, "C++"},
        {"Which keyword allocates memory dynamically in C++?", "malloc", "new", "alloc", "create", 2, "C++"},
        {"Which header is needed for cout?", "<stdio.h>", "<string>", "<iostream>", "<cmath>", 3, "C++"},
        {"What is the capital of Pakistan?", "Karachi", "Lahore", "Islamabad", "Peshawar", 3, "General"},
        {"How many continents are there?", "5", "6", "7", "8", 3, "General"},
    };
    int n = sizeof(data) / sizeof(data[0]);
    for (int i = 0; i < n; i++) {
        string opts[NUM_OPTIONS] = {data[i].a, data[i].b, data[i].c, data[i].d};
        bank.addQuestion(data[i].t, opts, data[i].ans, data[i].cat, false);
    }
}

void adminMenu(QuestionBank &bank, ResultManager &rm) {
    while (true) {
        cout << "\n  ========== ADMIN MENU ==========\n"
             << "  1. Add question\n"
             << "  2. Delete question\n"
             << "  3. Display all questions\n"
             << "  4. Search question by ID (linear search)\n"
             << "  5. Search question by keyword (linear search)\n"
             << "  6. Undo last added question (stack)\n"
             << "  7. View results sorted by roll no. (insertion sort)\n"
             << "  8. Quiz statistics\n"
             << "  0. Back\n";
        int ch = readInt("  Choice: ", 0, 8);
        line();
        switch (ch) {
            case 1: addQuestionMenu(bank); break;
            case 2: {
                int id = readInt("  Enter question ID to delete: ", 1, 1000000);
                if (bank.deleteQuestion(id)) cout << "  Question deleted.\n";
                else cout << "  Question not found.\n";
                break;
            }
            case 3: bank.displayAll(); break;
            case 4: {
                int id = readInt("  Enter question ID: ", 1, 1000000);
                Question *q = bank.searchById(id);
                if (q) QuestionBank::printQuestion(q, true);
                else cout << "  Question not found.\n";
                break;
            }
            case 5: {
                string key = readLine("  Enter keyword: ");
                int f = bank.searchByKeyword(key);
                cout << "  " << f << " question(s) found.\n";
                break;
            }
            case 6: bank.undoLastAdd(); break;
            case 7: rm.showByRoll(); break;
            case 8: rm.showStatistics(); break;
            case 0: return;
        }
    }
}

// ============================================================
//  8. MAIN
// ============================================================
int main() {
    srand((unsigned)time(NULL));
    QuestionBank bank;
    ResultManager rm;
    loadSampleQuestions(bank);

    const string ADMIN_PASSWORD = "admin123";

    cout << "============================================================\n"
         << "              QUIZ MANAGEMENT SYSTEM (DSA)\n"
         << "============================================================\n";

    while (true) {
        cout << "\n  ========== MAIN MENU ==========\n"
             << "  1. Admin panel\n"
             << "  2. Take quiz\n"
             << "  3. Leaderboard (bubble sort)\n"
             << "  4. Search student result (binary search)\n"
             << "  0. Exit\n";
        int ch = readInt("  Choice: ", 0, 4);
        line();
        switch (ch) {
            case 1: {
                string pass = readLine("  Admin password: ");
                if (pass == ADMIN_PASSWORD) adminMenu(bank, rm);
                else cout << "  Wrong password!\n";
                break;
            }
            case 2: takeQuiz(bank, rm); break;
            case 3: rm.showLeaderboard(); break;
            case 4: {
                int roll = readInt("  Enter roll number: ", 1, 1000000);
                rm.searchStudent(roll);
                break;
            }
            case 0:
                cout << "  Goodbye!\n";
                return 0;
        }
    }
}
