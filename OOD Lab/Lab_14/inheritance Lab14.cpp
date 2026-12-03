#include <iostream>
#include <string>

using namespace std;

// ==========================================
// TASK 1: BASE CLASS (Person)
// ==========================================
class Person {
protected:
    string name;
    int age;

public:
    Person(string n, int a) {
        name = n;
        age = a;
        cout << "Person constructor: " << name << endl;
    }

    ~Person() {
        cout << "Person destructor: " << name << endl;
    }

    void display() {
        cout << "Name: " << name << ", Age: " << age << endl;
    }

    void birthday() {
        age++;
    }
};

// ==========================================
// TASK 2: DERIVED CLASS (Student)
// ==========================================
class Student : public Person {
private:
    int rollNo;
    float cgpa;

public:
    Student(string n, int a, int r, float c) : Person(n, a) {
        rollNo = r;
        cgpa = c;
        cout << "Student constructor: " << name << endl;
    }

    ~Student() {
        cout << "Student destructor: " << name << endl;
    }

    void display() {
        Person::display();
        cout << "Roll number: " << rollNo << ", CGPA: " << cgpa << endl;
    }
};

// ==========================================
// TASK 3: DERIVED CLASS (Teacher)
// ==========================================
class Teacher : public Person {
private:
    string subject;

public:
    Teacher(string n, int a, string s) : Person(n, a) {
        subject = s;
        cout << "Teacher constructor: " << name << endl;
    }

    ~Teacher() {
        cout << "Teacher destructor: " << name << endl;
    }

    void display() {
        Person::display();
        cout << "Subject: " << subject << endl;
    }
};

// ==========================================
// TASK 4: MAIN DRIVER
// ==========================================
int main() {
    cout << "Part 1" << endl;
    Person p("Ali", 30);
    p.display();

    cout << "\nPart 2" << endl;
    Student s("Sara", 20, 1001, 3.5);
    s.display();
    s.birthday();
    s.display();

    cout << "\nPart 3" << endl;
    Teacher t("Usman", 40, "Data Structures");
    t.display();

    cout << "\nPart 4" << endl;
    {
        Student temp("Hina", 19, 1002, 3.8);
        cout << "Inside the block" << endl;
    }
    cout << "Block finished" << endl;

    cout << "End of main" << endl;
    return 0;
}