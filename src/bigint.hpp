#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <algorithm>

struct BigInt {
    static constexpr int BASE = 1000000000;
    static constexpr int WIDTH = 9;
    int sign = 1;
    std::vector<int> d;

    BigInt() = default;
    BigInt(long long v) { *this = v; }
    BigInt(const std::string& s) { read(s); }

    BigInt& operator=(long long v) {
        sign = (v < 0) ? -1 : 1;
        if (v < 0) v = -v;
        d.clear();
        for (; v > 0; v /= BASE) d.push_back(v % BASE);
        return *this;
    }

    void trim() {
        while (!d.empty() && d.back() == 0) d.pop_back();
        if (d.empty()) sign = 1;
    }

    bool isZero() const { return d.empty(); }

    // Unary operators
    BigInt operator-() const {
        BigInt res = *this;
        if (!res.isZero()) res.sign = -res.sign;
        return res;
    }
    BigInt operator+() const { return *this; }

    BigInt abs() const {
        BigInt res = *this;
        res.sign = 1;
        return res;
    }

    // Comparisons (Symmetric for left-hand & right-hand primitives)
    int cmpAbs(const BigInt& o) const {
        if (d.size() != o.d.size()) return d.size() < o.d.size() ? -1 : 1;
        for (int i = (int)d.size() - 1; i >= 0; --i)
            if (d[i] != o.d[i]) return d[i] < o.d[i] ? -1 : 1;
        return 0;
    }

    friend bool operator<(const BigInt& a, const BigInt& b) {
        if (a.sign != b.sign) return a.sign < b.sign;
        return a.sign * a.cmpAbs(b) < 0;
    }
    friend bool operator>(const BigInt& a, const BigInt& b) { return b < a; }
    friend bool operator<=(const BigInt& a, const BigInt& b) { return !(b < a); }
    friend bool operator>=(const BigInt& a, const BigInt& b) { return !(a < b); }
    friend bool operator==(const BigInt& a, const BigInt& b) { return a.sign == b.sign && a.d == b.d; }
    friend bool operator!=(const BigInt& a, const BigInt& b) { return !(a == b); }

    // Addition & Subtraction (Symmetric)
    friend BigInt operator+(const BigInt& a, const BigInt& b) {
        if (a.sign == b.sign) {
            BigInt res;
            res.sign = a.sign;
            long long carry = 0;
            for (size_t i = 0; i < std::max(a.d.size(), b.d.size()) || carry; ++i) {
                long long sum = carry + (i < a.d.size() ? a.d[i] : 0) + (i < b.d.size() ? b.d[i] : 0);
                res.d.push_back(sum % BASE);
                carry = sum / BASE;
            }
            return res;
        }
        return a - (-b);
    }

    friend BigInt operator-(const BigInt& a, const BigInt& b) {
        if (a.sign != b.sign) return a + (-b);
        if (a.cmpAbs(b) >= 0) {
            BigInt res = a;
            long long carry = 0;
            for (size_t i = 0; i < b.d.size() || carry; ++i) {
                long long cur = res.d[i] - carry - (i < b.d.size() ? b.d[i] : 0);
                carry = cur < 0;
                if (carry) cur += BASE;
                res.d[i] = cur;
            }
            res.trim();
            return res;
        }
        return -(b - a);
    }

    // Multiplication (Symmetric)
    friend BigInt operator*(const BigInt& a, const BigInt& b) {
        BigInt res;
        res.sign = a.sign * b.sign;
        res.d.assign(a.d.size() + b.d.size(), 0);
        for (size_t i = 0; i < a.d.size(); ++i) {
            long long carry = 0;
            for (size_t j = 0; j < b.d.size() || carry; ++j) {
                long long cur = res.d[i + j] + a.d[i] * 1LL * (j < b.d.size() ? b.d[j] : 0) + carry;
                res.d[i + j] = cur % BASE;
                carry = cur / BASE;
            }
        }
        res.trim();
        return res;
    }

    // Division & Modulo (Symmetric)
    static std::pair<BigInt, BigInt> divmod(const BigInt& a1, const BigInt& b1) {
        int norm = BASE / (b1.d.back() + 1);
        BigInt a = a1.abs() * norm;
        BigInt b = b1.abs() * norm;
        BigInt q, r;
        q.d.resize(a.d.size());

        for (int i = (int)a.d.size() - 1; i >= 0; --i) {
            r *= BASE;
            r += a.d[i];
            int s1 = r.d.size() <= b.d.size() ? 0 : r.d[b.d.size()];
            int s2 = r.d.size() <= b.d.size() - 1 ? 0 : r.d[b.d.size() - 1];
            int d_est = (1LL * BASE * s1 + s2) / b.d.back();
            r -= b * d_est;
            while (r < 0) {
                r += b;
                --d_est;
            }
            q.d[i] = d_est;
        }
        q.sign = a1.sign * b1.sign;
        r.sign = a1.sign;
        q.trim();
        r.trim();
        return {q, r.divSmall(norm)};
    }

    BigInt divSmall(int v) const {
        BigInt res = *this;
        if (v < 0) { res.sign = -res.sign; v = -v; }
        long long rem = 0;
        for (int i = (int)res.d.size() - 1; i >= 0; --i) {
            long long cur = res.d[i] + rem * BASE;
            res.d[i] = cur / v;
            rem = cur % v;
        }
        res.trim();
        return res;
    }

    friend BigInt operator/(const BigInt& a, const BigInt& b) { return divmod(a, b).first; }
    friend BigInt operator%(const BigInt& a, const BigInt& b) { return divmod(a, b).second; }

    // Compound Assignments
    BigInt& operator+=(const BigInt& o) { return *this = *this + o; }
    BigInt& operator-=(const BigInt& o) { return *this = *this - o; }
    BigInt& operator*=(const BigInt& o) { return *this = *this * o; }
    BigInt& operator/=(const BigInt& o) { return *this = *this / o; }
    BigInt& operator%=(const BigInt& o) { return *this = *this % o; }

    BigInt& operator++() { return *this += 1; }
    BigInt operator++(int) { BigInt t = *this; ++(*this); return t; }
    BigInt& operator--() { return *this -= 1; }
    BigInt operator--(int) { BigInt t = *this; --(*this); return t; }

    // String & Stream I/O
    void read(const std::string& s) {
        sign = 1;
        d.clear();
        int pos = 0;
        while (pos < (int)s.size() && (s[pos] == '-' || s[pos] == '+')) {
            if (s[pos] == '-') sign = -sign;
            ++pos;
        }
        for (int i = (int)s.size() - 1; i >= pos; i -= WIDTH) {
            int start = std::max(pos, i - WIDTH + 1);
            d.push_back(std::stoi(s.substr(start, i - start + 1)));
        }
        trim();
    }

    friend std::istream& operator>>(std::istream& in, BigInt& v) {
        std::string s;
        in >> s;
        v.read(s);
        return in;
    }

    friend std::ostream& operator<<(std::ostream& out, const BigInt& v) {
        if (v.sign == -1 && !v.isZero()) out << '-';
        if (v.d.empty()) return out << 0;
        out << v.d.back();
        for (int i = (int)v.d.size() - 2; i >= 0; --i)
            out << std::setw(WIDTH) << std::setfill('0') << v.d[i];
        return out;
    }
};
