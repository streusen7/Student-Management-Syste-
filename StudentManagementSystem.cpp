#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <limits>
#include <iomanip>

using namespace std;

struct Student {
    int id{};
    string name;
    int age{};
    string course;
    double gpa{};
};

// ---------- Utility I/O helpers ----------
string read_line(const string& prompt) {
    cout << prompt;
    string s;
    getline(cin, s);
    return s;
}

string sanitize_commas(string s) {
    // Remove commas to avoid breaking CSV format
    s.erase(remove(s.begin(), s.end(), ','), s.end());
    return s;
}

template <typename T>
bool try_parse(const string& text, T& out) {
    istringstream iss(text);
    iss >> out;
    return !text.empty() && iss.eof() && !iss.fail();
}

template <typename T>
T read_number(const string& prompt, T minVal, T maxVal) {
    while (true) {
        string input = read_line(prompt);
        T value{};
        if (try_parse(input, value) && value >= minVal && value <= maxVal) {
            return value;
        }
        cout << "Invalid input. Enter a number between " << minVal << " and " << maxVal << ".\n";
    }
}

// ---------- Persistence (CSV) ----------
const string DB_FILE = "students.csv";

void save_students(const vector<Student>& students) {
    ofstream ofs(DB_FILE, ios::trunc);
    if (!ofs) {
        cerr << "Error: cannot open " << DB_FILE << " for writing.\n";
        return;
    }
    ofs << "id,name,age,course,gpa\n";
    for (const auto& s : students) {
        ofs << s.id << ","
            << s.name << ","
            << s.age << ","
            << s.course << ","
            << s.gpa << "\n";
    }
}

vector<Student> load_students() {
    vector<Student> students;
    ifstream ifs(DB_FILE);
    if (!ifs) {
        return students; // No file yet
    }
    string line;
    getline(ifs, line); // skip header
    while (getline(ifs, line)) {
        istringstream ss(line);
        string col;
        Student s;
        if (!getline(ss, col, ',')) continue;
        try_parse(col, s.id);

        if (!getline(ss, col, ',')) continue;
        s.name = col;

        if (!getline(ss, col, ',')) continue;
        try_parse(col, s.age);

        if (!getline(ss, col, ',')) continue;
        s.course = col;

        if (!getline(ss, col, ',')) continue;
        try_parse(col, s.gpa);

        students.push_back(s);
    }
    return students;
}

// ---------- Core logic ----------
int next_id(const vector<Student>& students) {
    int maxId = 0;
    for (const auto& s : students) maxId = max(maxId, s.id);
    return maxId + 1;
}

int find_index_by_id(const vector<Student>& students, int id) {
    for (size_t i = 0; i < students.size(); ++i) {
        if (students[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

void add_student(vector<Student>& students) {
    Student s;
    s.id = next_id(students);
    cout << "\n-- Add Student --\n";
    s.name = sanitize_commas(read_line("Name: "));
    s.age = read_number<int>("Age (10–120): ", 10, 120);
    s.course = sanitize_commas(read_line("Course: "));
    s.gpa = read_number<double>("GPA (0.0–4.0): ", 0.0, 4.0);

    students.push_back(s);
    save_students(students);
    cout << "Added student with ID " << s.id << ".\n";
}

void list_students(const vector<Student>& students) {
    cout << "\n-- Student List --\n";
    if (students.empty()) {
        cout << "No records.\n";
        return;
    }
    cout << left
        << setw(6) << "ID"
        << setw(24) << "Name"
        << setw(8) << "Age"
        << setw(20) << "Course"
        << setw(6) << "GPA"
        << "\n";
    cout << string(64, '-') << "\n";
    for (const auto& s : students) {
        cout << left
            << setw(6) << s.id
            << setw(24) << s.name.substr(0, 22)
            << setw(8) << s.age
            << setw(20) << s.course.substr(0, 18)
            << setw(6) << fixed << setprecision(2) << s.gpa
            << "\n";
    }
}

void search_student(const vector<Student>& students) {
    cout << "\n-- Search Student --\n";
    int id = read_number<int>("Enter ID: ", 1, numeric_limits<int>::max());
    int idx = find_index_by_id(students, id);
    if (idx == -1) {
        cout << "Not found.\n";
        return;
    }
    const auto& s = students[idx];
    cout << "ID: " << s.id << "\n"
        << "Name: " << s.name << "\n"
        << "Age: " << s.age << "\n"
        << "Course: " << s.course << "\n"
        << "GPA: " << s.gpa << "\n";
}

void update_student(vector<Student>& students) {
    cout << "\n-- Update Student --\n";
    int id = read_number<int>("Enter ID to update: ", 1, numeric_limits<int>::max());
    int idx = find_index_by_id(students, id);
    if (idx == -1) {
        cout << "Not found.\n";
        return;
    }
    auto& s = students[idx];

    cout << "Leave blank to keep current value.\n";
    string in;

    in = read_line("Name [" + s.name + "]: ");
    if (!in.empty()) s.name = sanitize_commas(in);

    in = read_line("Age [" + to_string(s.age) + "]: ");
    if (!in.empty()) {
        int v{};
        if (try_parse(in, v) && v >= 10 && v <= 120) s.age = v;
        else cout << "Invalid age, keeping " << s.age << ".\n";
    }

    in = read_line("Course [" + s.course + "]: ");
    if (!in.empty()) s.course = sanitize_commas(in);

    in = read_line("GPA [" + to_string(s.gpa) + "]: ");
    if (!in.empty()) {
        double g{};
        if (try_parse(in, g) && g >= 0.0 && g <= 4.0) s.gpa = g;
        else cout << "Invalid GPA, keeping " << s.gpa << ".\n";
    }

    save_students(students);
    cout << "Updated.\n";
}

void delete_student(vector<Student>& students) {
    cout << "\n-- Delete Student --\n";
    int id = read_number<int>("Enter ID to delete: ", 1, numeric_limits<int>::max());
    int idx = find_index_by_id(students, id);
    if (idx == -1) {
        cout << "Not found.\n";
        return;
    }
    string confirm = read_line("Type YES to confirm deletion: ");
    if (confirm == "YES") {
        students.erase(students.begin() + idx);
        save_students(students);
        cout << "Deleted.\n";
    }
    else {
        cout << "Cancelled.\n";
    }
}

int menu() {
    cout << "\n===== Student Management =====\n"
        << "1) Add student\n"
        << "2) List students\n"
        << "3) Search by ID\n"
        << "4) Update student\n"
        << "5) Delete student\n"
        << "0) Exit\n";
    return read_number<int>("Choose: ", 0, 5);
}

int main() {
    cin.sync_with_stdio(false);

    auto students = load_students();
    while (true) {
        int choice = menu();
        switch (choice) {
        case 1: add_student(students); break;
        case 2: list_students(students); break;
        case 3: search_student(students); break;
        case 4: update_student(students); break;
        case 5: delete_student(students); break;
        case 0: cout << "Goodbye!\n"; return 0;
        }
    }
}
