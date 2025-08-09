#include <bits/stdc++.h>
#include "json.hpp" // place json.hpp in same folder
#include <boost/multiprecision/cpp_int.hpp>

using json = nlohmann::json;
using boost::multiprecision::cpp_int;
using namespace std;

// ---------- gcd for cpp_int ----------
cpp_int big_gcd(cpp_int a, cpp_int b) {
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b != 0) {
        cpp_int t = a % b;
        a = b;
        b = t;
    }
    return a;
}

// ---------- Fraction with cpp_int ----------
struct Fraction {
    cpp_int num;
    cpp_int den;

    Fraction(cpp_int n = 0, cpp_int d = 1) {
        if (d == 0) throw runtime_error("Denominator zero");
        if (d < 0) { n = -n; d = -d; }
        cpp_int g = big_gcd((n < 0) ? -n : n, (d < 0) ? -d : d);
        num = n / g;
        den = d / g;
    }

    static Fraction fromInt(const cpp_int &n) { return Fraction(n, 1); }

    Fraction operator+(const Fraction &o) const {
        cpp_int n = num * o.den + o.num * den;
        cpp_int d = den * o.den;
        return Fraction(n, d);
    }
    Fraction operator-(const Fraction &o) const {
        cpp_int n = num * o.den - o.num * den;
        cpp_int d = den * o.den;
        return Fraction(n, d);
    }
    Fraction operator*(const Fraction &o) const {
        cpp_int n = num * o.num;
        cpp_int d = den * o.den;
        return Fraction(n, d);
    }
    Fraction operator/(const Fraction &o) const {
        if (o.num == 0) throw runtime_error("Division by zero fraction");
        cpp_int n = num * o.den;
        cpp_int d = den * o.num;
        return Fraction(n, d);
    }

    string toString() const {
        std::ostringstream oss;
        oss << num;
        if (den != 1) { oss << "/" << den; }
        return oss.str();
    }

    string toIntegerStringIfExact() const {
        cpp_int rem = num % den;
        if (rem != 0) throw runtime_error("Result is not integer: " + toString());
        cpp_int val = num / den;
        std::ostringstream oss; oss << val;
        return oss.str();
    }
};

// ---------- decode base-coded value string to cpp_int ----------
cpp_int decodeValueToCppInt(const string &valueStr, const string &baseStr) {
    int base = 0;
    try {
        base = stoi(baseStr);
    } catch (...) {
        throw runtime_error("Invalid base: " + baseStr);
    }
    if (base < 2 || base > 36) throw runtime_error("Unsupported base: " + baseStr);

    string s;
    for (char c : valueStr) if (!isspace((unsigned char)c)) s.push_back(std::tolower(c));
    if (s.empty()) return cpp_int(0);

    cpp_int acc = 0;
    cpp_int b = base;
    for (char ch : s) {
        int digit;
        if (ch >= '0' && ch <= '9') digit = ch - '0';
        else if (ch >= 'a' && ch <= 'z') digit = ch - 'a' + 10;
        else throw runtime_error(string("Invalid digit in value: ") + ch);
        if (digit >= base) throw runtime_error(string("Digit not valid for base ") + to_string(base));
        acc = acc * b + cpp_int(digit);
    }
    return acc;
}

// ---------- Lagrange interpolation at x=0 ----------
Fraction lagrangeAtZero(const vector<pair<cpp_int, cpp_int>> &points) {
    size_t k = points.size();
    Fraction result = Fraction::fromInt(0);
    for (size_t i = 0; i < k; ++i) {
        Fraction numerator = Fraction::fromInt(points[i].second);
        for (size_t j = 0; j < k; ++j) {
            if (j == i) continue;
            cpp_int negXj = -points[j].first;
            cpp_int denom = points[i].first - points[j].first;
            if (denom == 0) throw runtime_error("Duplicate x values encountered");
            Fraction factor = Fraction(negXj, denom);
            numerator = numerator * factor;
        }
        result = result + numerator;
    }
    return result;
}

int main(int argc, char* argv[]) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string filename = "input.json";
    if (argc >= 2) filename = argv[1];

    ifstream ifs(filename);
    if (!ifs.is_open()) {
        cerr << "File not found: " << filename << "\n";
        return 1;
    }

    json j;
    try {
        ifs >> j;
    } catch (const std::exception &e) {
        cerr << "Failed to parse JSON: " << e.what() << "\n";
        return 1;
    }

    if (!j.contains("keys") || !j["keys"].is_object()) {
        cerr << "Invalid JSON: missing keys object\n";
        return 1;
    }

    int n = 0, k = 0;
    try {
        n = j["keys"].value("n", 0);
        k = j["keys"].value("k", 0);
    } catch (...) {
        cerr << "Invalid keys.n or keys.k\n";
        return 1;
    }
    if (k <= 0) {
        cerr << "Invalid keys.k\n";
        return 1;
    }

    vector<tuple<long long, cpp_int, string>> entries;
    for (auto it = j.begin(); it != j.end(); ++it) {
        string key = it.key();
        if (key == "keys") continue;
        auto obj = it.value();
        if (!obj.is_object() || !obj.contains("base") || !obj.contains("value")) continue;
        string baseStr = obj["base"].get<string>();
        string valueStr = obj["value"].get<string>();
        long long keyNum = 0;
        try {
            keyNum = stoll(key);
        } catch (...) {
            continue;
        }
        cpp_int x = cpp_int(keyNum);
        cpp_int y;
        try {
            y = decodeValueToCppInt(valueStr, baseStr);
        } catch (const exception &e) {
            cerr << "Error decoding value for key " << key << ": " << e.what() << "\n";
            return 1;
        }
        entries.emplace_back(keyNum, y, key);
    }

    if ((int)entries.size() < k) {
        cerr << "Not enough points provided: have " << entries.size() << ", need " << k << "\n";
        return 1;
    }

    // sort
    sort(entries.begin(), entries.end(),
         [](const auto &a, const auto &b) {
             return get<0>(a) < get<0>(b);
         });

    // take first k points for interpolation
    vector<pair<cpp_int, cpp_int>> points;
    for (int i = 0; i < k; ++i) {
        points.push_back({ cpp_int(get<0>(entries[i])), get<1>(entries[i]) });
    }

    try {
        Fraction secret = lagrangeAtZero(points);
        cout << secret.toIntegerStringIfExact() << "\n";
    } catch (const exception &e) {
        cerr << "Error computing secret: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
