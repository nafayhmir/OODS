#include <iostream>
#include <fstream>
#include <list>
#include <stack>
#include <string>
#include <cfloat>

using namespace std;

// ==========================================
// STRUCT FOR ADJACENCY LIST NODES
// ==========================================
struct graphNode {
    int AdjNode;
    double weight;
};

// ==========================================
// TASK 1: WEIGHTED GRAPH MATRIX CLASS
// ==========================================
class wtdGraphMatrix {
private:
    double **wtdMat;
    double *smallestWeight;
    int *pred;
    int gSize;

public:
    wtdGraphMatrix() {
        wtdMat = NULL;
        smallestWeight = NULL;
        pred = NULL;
        gSize = 0;
    }

    ~wtdGraphMatrix() {
        if (wtdMat != NULL) {
            for (int i = 0; i < gSize; i++) {
                delete[] wtdMat[i];
            }
            delete[] wtdMat;
        }
        delete[] smallestWeight;
        delete[] pred;
    }

    void createWtdGraph(string fileName) {
        ifstream infile(fileName);
        if (!infile) {
            cout << "Cannot open file " << fileName << endl;
            return;
        }
        infile >> gSize;
        smallestWeight = new double[gSize];
        pred = new int[gSize];
        wtdMat = new double*[gSize];

        for (int i = 0; i < gSize; i++) {
            wtdMat[i] = new double[gSize];
            for (int j = 0; j < gSize; j++) {
                wtdMat[i][j] = DBL_MAX;
            }
        }

        int vertex, neighbor;
        double weight;
        for (int i = 0; i < gSize; i++) {
            infile >> vertex;
            infile >> neighbor;
            while (neighbor != -999) {
                infile >> weight;
                wtdMat[vertex][neighbor] = weight;
                infile >> neighbor;
            }
        }
        infile.close();
    }

    void printGraph() {
        cout << "Adjacency matrix" << endl;
        for (int i = 0; i < gSize; i++) {
            cout << i << ": ";
            for (int j = 0; j < gSize; j++) {
                if (wtdMat[i][j] == DBL_MAX)
                    cout << "- ";
                else
                    cout << wtdMat[i][j] << " ";
            }
            cout << endl;
        }
    }

    void shortestPath(int vertex) {
        bool *weightFound = new bool[gSize];
        for (int i = 0; i < gSize; i++) {
            smallestWeight[i] = DBL_MAX;
            pred[i] = -1;
            weightFound[i] = false;
        }
        smallestWeight[vertex] = 0;

        for (int count = 0; count < gSize; count++) {
            double minWeight = DBL_MAX;
            int v = -1;

            for (int j = 0; j < gSize; j++) {
                if (!weightFound[j] && smallestWeight[j] < minWeight) {
                    minWeight = smallestWeight[j];
                    v = j;
                }
            }

            if (v == -1) break;

            weightFound[v] = true;

            for (int w = 0; w < gSize; w++) {
                if (!weightFound[w] && wtdMat[v][w] != DBL_MAX) {
                    if (smallestWeight[v] + wtdMat[v][w] < smallestWeight[w]) {
                        smallestWeight[w] = smallestWeight[v] + wtdMat[v][w];
                        pred[w] = v;
                    }
                }
            }
        }
        delete[] weightFound;
    }

    void printShortestDistance(int vertex) {
        cout << "Source vertex: " << vertex << endl;
        for (int j = 0; j < gSize; j++) {
            cout << "To " << j << ": ";
            if (smallestWeight[j] == DBL_MAX) {
                cout << "unreachable" << endl;
            } else {
                cout << "distance " << smallestWeight[j] << ", path ";
                stack<int> s;
                int curr = j;
                while (curr != -1) {
                    s.push(curr);
                    curr = pred[curr];
                }
                while (!s.empty()) {
                    cout << s.top() << " ";
                    s.pop();
                }
                cout << endl;
            }
        }
    }
};

// ==========================================
// TASK 2: WEIGHTED GRAPH LIST CLASS
// ==========================================
class wtdGraphList {
private:
    list<graphNode> *Array;
    double *smallestWeight;
    int *pred;
    int gSize;

public:
    wtdGraphList() {
        Array = NULL;
        smallestWeight = NULL;
        pred = NULL;
        gSize = 0;
    }

    ~wtdGraphList() {
        delete[] Array;
        delete[] smallestWeight;
        delete[] pred;
    }

    void createWtdGraph(string fileName) {
        ifstream infile(fileName);
        if (!infile) {
            cout << "Cannot open file " << fileName << endl;
            return;
        }
        infile >> gSize;
        smallestWeight = new double[gSize];
        pred = new int[gSize];
        Array = new list<graphNode>[gSize];

        int vertex, neighbor;
        double weight;
        for (int i = 0; i < gSize; i++) {
            infile >> vertex;
            infile >> neighbor;
            while (neighbor != -999) {
                infile >> weight;
                Array[vertex].push_back({neighbor, weight});
                infile >> neighbor;
            }
        }
        infile.close();
    }

    void printGraph() {
        cout << "Adjacency list" << endl;
        for (int i = 0; i < gSize; i++) {
            cout << i << ": ";
            for (const auto &node : Array[i]) {
                cout << node.AdjNode << "(" << node.weight << ") ";
            }
            cout << endl;
        }
    }

    void shortestPath(int vertex) {
        bool *weightFound = new bool[gSize];
        for (int i = 0; i < gSize; i++) {
            smallestWeight[i] = DBL_MAX;
            pred[i] = -1;
            weightFound[i] = false;
        }
        smallestWeight[vertex] = 0;

        for (int count = 0; count < gSize; count++) {
            double minWeight = DBL_MAX;
            int v = -1;

            for (int j = 0; j < gSize; j++) {
                if (!weightFound[j] && smallestWeight[j] < minWeight) {
                    minWeight = smallestWeight[j];
                    v = j;
                }
            }

            if (v == -1) break;

            weightFound[v] = true;

            for (const auto &edge : Array[v]) {
                int w = edge.AdjNode;
                double weight = edge.weight;
                if (!weightFound[w]) {
                    if (smallestWeight[v] + weight < smallestWeight[w]) {
                        smallestWeight[w] = smallestWeight[v] + weight;
                        pred[w] = v;
                    }
                }
            }
        }
        delete[] weightFound;
    }

    void printShortestDistance(int vertex) {
        cout << "Source vertex: " << vertex << endl;
        for (int j = 0; j < gSize; j++) {
            cout << "To " << j << ": ";
            if (smallestWeight[j] == DBL_MAX) {
                cout << "unreachable" << endl;
            } else {
                cout << "distance " << smallestWeight[j] << ", path ";
                stack<int> s;
                int curr = j;
                while (curr != -1) {
                    s.push(curr);
                    curr = pred[curr];
                }
                while (!s.empty()) {
                    cout << s.top() << " ";
                    s.pop();
                }
                cout << endl;
            }
        }
    }
};

// ==========================================
// TASK 3: MAIN DRIVER
// ==========================================
int main() {
    cout << "Part 1: wgraph1.txt" << endl;
    wtdGraphMatrix gMat1;
    gMat1.createWtdGraph("wgraph1.txt");
    gMat1.printGraph();
    gMat1.shortestPath(0);
    gMat1.printShortestDistance(0);
    gMat1.shortestPath(2);
    gMat1.printShortestDistance(2);

    cout << "\nPart 2: wgraph1.txt" << endl;
    wtdGraphList gList1;
    gList1.createWtdGraph("wgraph1.txt");
    gList1.printGraph();
    gList1.shortestPath(0);
    gList1.printShortestDistance(0);
    gList1.shortestPath(2);
    gList1.printShortestDistance(2);

    cout << "\nPart 3: wgraph2.txt" << endl;
    wtdGraphMatrix gMat2;
    gMat2.createWtdGraph("wgraph2.txt");
    gMat2.shortestPath(2);
    gMat2.printShortestDistance(2);

    wtdGraphList gList2;
    gList2.createWtdGraph("wgraph2.txt");
    gList2.shortestPath(2);
    gList2.printShortestDistance(2);

    return 0;
}