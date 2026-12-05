//==============================================================
// Assig#  : A-04 (CS2021 OODS, Fall 2026) - Huffman Compression
// Name    : Nafayh Akhlaq
// Roll#   : 25i-6180
// Notes   : WORKING: menu, encoding, codes stored inside the
//           compressed file, decoding without the original,
//           compression analysis, round-trip verification.
//           NOT WORKING: (none known)
//==============================================================
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;
namespace fs = std::filesystem;   // kept as an alias for filesystem calls
using Bytes = vector<uint8_t>;

//--------------------------------------------------------------
// File helpers
//--------------------------------------------------------------
Bytes readFile(const string& path) {
    ifstream in(path, ios::binary);
    if (!in) throw runtime_error("Cannot open file: " + path);
    return Bytes(istreambuf_iterator<char>(in), istreambuf_iterator<char>());
}

void writeFile(const string& path, const Bytes& data) {
    ofstream out(path, ios::binary);
    if (!out) throw runtime_error("Cannot create file: " + path);
    out.write(reinterpret_cast<const char*>(data.data()), static_cast<streamsize>(data.size()));
}

//--------------------------------------------------------------
// Bit-level writer / reader (MSB first)
//--------------------------------------------------------------
class BitWriter {
public:
    void putBit(bool bit) {
        cur_ = static_cast<uint8_t>((cur_ << 1) | (bit ? 1 : 0));
        if (++filled_ == 8) {
            bytes_.push_back(cur_);
            cur_ = 0;
            filled_ = 0;
        }
    }

    void writeBits(uint64_t value, int count) {
        for (int i = count - 1; i >= 0; --i) putBit((value >> i) & 1);
    }

    Bytes finish() {
        if (filled_ > 0) {
            bytes_.push_back(static_cast<uint8_t>(cur_ << (8 - filled_)));
            cur_ = 0;
            filled_ = 0;
        }
        return bytes_;
    }

private:
    Bytes bytes_;
    uint8_t cur_ = 0;
    int filled_ = 0;
};

class BitReader {
public:
    BitReader(const Bytes& data, size_t startByte)
        : data_(data), pos_(startByte * 8) {}

    bool getBit() {
        if (pos_ >= data_.size() * 8)
            throw runtime_error("Unexpected end of compressed data");
        bool bit = (data_[pos_ / 8] >> (7 - pos_ % 8)) & 1;
        ++pos_;
        return bit;
    }

    uint64_t readBits(int count) {
        uint64_t value = 0;
        for (int i = 0; i < count; ++i) value = (value << 1) | (getBit() ? 1 : 0);
        return value;
    }

private:
    const Bytes& data_;
    size_t pos_;
};

//--------------------------------------------------------------
// Huffman codec
//
// Compressed file layout:
//   [4 bytes]  signature "HUFF"
//   [bits]     16 bits : number of distinct symbols N
//   [bits]     N times : 8 bits symbol, 16 bits code length L, L bits code
//   [bits]     64 bits : total number of encoded data bits
//   [bits]     encoded data
//--------------------------------------------------------------
class Huffman {
public:
    using CodeTable = map<uint8_t, string>;

    static Bytes encode(const Bytes& input, CodeTable& codesOut);
    static Bytes decode(const Bytes& compressed);

private:
    struct Node {
        uint8_t symbol = 0;
        uint64_t freq = 0;
        uint64_t order = 0;              // tie-breaker for deterministic trees
        shared_ptr<Node> left, right;
    };
    using NodePtr = shared_ptr<Node>;

    struct Compare {
        bool operator()(const NodePtr& a, const NodePtr& b) const {
            if (a->freq != b->freq) return a->freq > b->freq;   // min-heap
            return a->order > b->order;
        }
    };

    static NodePtr buildTree(const vector<uint64_t>& freq);
    static void makeCodes(const NodePtr& node, const string& prefix, CodeTable& table);
};

Huffman::NodePtr Huffman::buildTree(const vector<uint64_t>& freq) {
    priority_queue<NodePtr, vector<NodePtr>, Compare> pq;
    uint64_t order = 0;

    for (int s = 0; s < 256; ++s) {
        if (freq[s] == 0) continue;
        auto leaf = make_shared<Node>();
        leaf->symbol = static_cast<uint8_t>(s);
        leaf->freq = freq[s];
        leaf->order = order++;
        pq.push(leaf);
    }
    if (pq.empty()) return nullptr;

    while (pq.size() > 1) {
        NodePtr a = pq.top(); pq.pop();
        NodePtr b = pq.top(); pq.pop();
        auto parent = make_shared<Node>();
        parent->freq = a->freq + b->freq;
        parent->order = order++;
        parent->left = a;
        parent->right = b;
        pq.push(parent);
    }
    return pq.top();
}

void Huffman::makeCodes(const NodePtr& node, const string& prefix, CodeTable& table) {
    if (!node) return;
    if (!node->left && !node->right) {
        // A file with only one distinct symbol still needs a 1-bit code.
        table[node->symbol] = prefix.empty() ? "0" : prefix;
        return;
    }
    makeCodes(node->left, prefix + '0', table);
    makeCodes(node->right, prefix + '1', table);
}

Bytes Huffman::encode(const Bytes& input, CodeTable& codes) {
    // 1. Frequencies
    vector<uint64_t> freq(256, 0);
    for (uint8_t b : input) freq[b]++;

    // 2. Tree and codes
    codes.clear();
    NodePtr root = buildTree(freq);
    if (root) makeCodes(root, "", codes);

    // 3. Total number of data bits
    uint64_t totalBits = 0;
    for (int s = 0; s < 256; ++s)
        if (freq[s]) totalBits += freq[s] * codes[static_cast<uint8_t>(s)].size();

    // 4. Write code table, bit count, then data
    BitWriter w;
    w.writeBits(codes.size(), 16);
    for (const auto& [sym, code] : codes) {
        w.writeBits(sym, 8);
        w.writeBits(code.size(), 16);
        for (char c : code) w.putBit(c == '1');
    }
    w.writeBits(totalBits, 64);
    for (uint8_t b : input)
        for (char c : codes[b]) w.putBit(c == '1');

    const string magic = "HUFF";
    Bytes out(magic.begin(), magic.end());
    Bytes body = w.finish();
    out.insert(out.end(), body.begin(), body.end());
    return out;
}

Bytes Huffman::decode(const Bytes& data) {
    if (data.size() < 4 || string(data.begin(), data.begin() + 4) != "HUFF")
        throw runtime_error("Not a valid Huffman-compressed file (bad signature).");

    BitReader r(data, 4);

    // Rebuild the decoding trie from the saved codes
    struct TNode { int child[2] = {-1, -1}; int symbol = -1; };
    vector<TNode> trie(1);

    size_t n = static_cast<size_t>(r.readBits(16));
    for (size_t i = 0; i < n; ++i) {
        uint8_t sym = static_cast<uint8_t>(r.readBits(8));
        size_t len = static_cast<size_t>(r.readBits(16));
        int cur = 0;
        for (size_t k = 0; k < len; ++k) {
            int bit = r.getBit() ? 1 : 0;
            if (trie[cur].child[bit] == -1) {
                int next = static_cast<int>(trie.size());
                trie[cur].child[bit] = next;
                trie.push_back(TNode{});
            }
            cur = trie[cur].child[bit];
        }
        trie[cur].symbol = sym;
    }

    // Decode the data bits
    uint64_t totalBits = r.readBits(64);
    Bytes out;
    int cur = 0;
    for (uint64_t i = 0; i < totalBits; ++i) {
        int bit = r.getBit() ? 1 : 0;
        cur = trie[cur].child[bit];
        if (cur == -1) throw runtime_error("Corrupted data: invalid code sequence");
        if (trie[cur].symbol != -1) {
            out.push_back(static_cast<uint8_t>(trie[cur].symbol));
            cur = 0;
        }
    }
    return out;
}

//--------------------------------------------------------------
// User interface helpers
//--------------------------------------------------------------
string prompt(const string& msg) {
    cout << msg;
    string s;
    getline(cin, s);
    const string ws = " \t\r\n\"'";   // also strips quotes from copied paths
    size_t b = s.find_first_not_of(ws);
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

string symbolToString(uint8_t c) {
    if (c == ' ')  return "' ' (space)";
    if (c == '\n') return "'\\n'";
    if (c == '\r') return "'\\r'";
    if (c == '\t') return "'\\t'";
    if (isprint(c)) return string("'") + static_cast<char>(c) + "'";
    ostringstream os;
    os << "0x" << hex << setw(2) << setfill('0') << static_cast<int>(c);
    return os.str();
}

void printAnalysis(uintmax_t orig, uintmax_t comp) {
    cout << "\n--- Compression Analysis ---\n"
         << "Original size   : " << orig << " bytes\n"
         << "Compressed size : " << comp << " bytes\n";
    if (orig == 0) {
        cout << "Input file is empty; nothing to compress.\n";
        return;
    }
    double ratio = static_cast<double>(orig) / static_cast<double>(comp);
    double saved = 100.0 * (1.0 - static_cast<double>(comp) / static_cast<double>(orig));
    cout << fixed << setprecision(2)
         << "Compression ratio: " << ratio << " : 1\n"
         << "Space saved      : " << saved << " %\n";
    if (saved <= 0)
        cout << "Note: the file is too small or too varied for Huffman coding to help,\n"
             << "      because the saved code table adds overhead.\n";
}

//--------------------------------------------------------------
// Menu actions
//--------------------------------------------------------------
void encodeMenu() {
    string inPath = prompt("Enter path of the text file to compress: ");
    Bytes original = readFile(inPath);

    Huffman::CodeTable codes;
    Bytes compressed = Huffman::encode(original, codes);

    string outPath = inPath + ".huf";
    writeFile(outPath, compressed);
    cout << "\nCompressed file written to: " << outPath << "\n";

    cout << "\n--- Huffman codes (stored inside the compressed file) ---\n";
    for (const auto& [sym, code] : codes)
        cout << "  " << symbolToString(sym) << " : " << code << "\n";

    // Compression analysis using real file sizes on disk
    printAnalysis(fs::file_size(inPath), fs::file_size(outPath));

    // Round-trip check: decode the file just written and compare
    Bytes restored = Huffman::decode(readFile(outPath));
    cout << "\n--- Verification ---\n"
         << (restored == original
               ? "PASSED: decoded text matches the original.\n"
               : "FAILED: decoded text differs from the original!\n");
}

void decodeMenu() {
    string inPath = prompt("Enter path of the compressed (.huf) file: ");
    Bytes compressed = readFile(inPath);
    Bytes restored = Huffman::decode(compressed);

    string outPath = prompt("Output path [Enter for default: " + inPath + ".restored.txt]: ");
    if (outPath.empty()) outPath = inPath + ".restored.txt";
    writeFile(outPath, restored);
    cout << "Restored " << restored.size() << " bytes -> " << outPath << "\n";

    string origPath = prompt("Original file path to verify against (Enter to skip): ");
    if (!origPath.empty()) {
        Bytes original = readFile(origPath);
        cout << (original == restored
                   ? "Verification PASSED: restored text matches the original.\n"
                   : "Verification FAILED: files differ.\n");
    }
}

//--------------------------------------------------------------
// Main menu
//--------------------------------------------------------------
int main() {
    while (true) {
        cout << "\n===== Huffman Compression Menu =====\n"
             << "1. Perform Encoding (compress a text file)\n"
             << "2. Perform Decoding (restore a compressed file)\n"
             << "0. Exit\n"
             << "Choice: ";
        string choice;
        getline(cin, choice);

        try {
            if (choice == "1")      encodeMenu();
            else if (choice == "2") decodeMenu();
            else if (choice == "0") break;
            else                    cout << "Invalid choice.\n";
        } catch (const exception& e) {
            cout << "Error: " << e.what() << "\n";
        }
    }
    cout << "Goodbye!\n";
    return 0;
}
