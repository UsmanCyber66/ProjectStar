#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <algorithm>
#include <sstream>
#include <cmath>

// ==========================================
// 1. Underlying Arbitrary-Precision Integer
// ==========================================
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
        unsigned long long uv = (v < 0) ? (0ULL - static_cast<unsigned long long>(v)) : v;
        d.clear();
        for (; uv > 0; uv /= BASE) d.push_back(uv % BASE);
        return *this;
    }

    void trim() {
        while (!d.empty() && d.back() == 0) d.pop_back();
        if (d.empty()) sign = 1;
    }

    bool isZero() const { return d.empty(); }

    BigInt operator-() const {
        BigInt res = *this;
        if (!res.isZero()) res.sign = -res.sign;
        return res;
    }

    BigInt abs() const {
        BigInt res = *this;
        res.sign = 1;
        return res;
    }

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
            while (r < 0) { r += b; --d_est; }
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

    BigInt& operator+=(const BigInt& o) { return *this = *this + o; }
    BigInt& operator-=(const BigInt& o) { return *this = *this - o; }
    BigInt& operator*=(const BigInt& o) { return *this = *this * o; }
    BigInt& operator/=(const BigInt& o) { return *this = *this / o; }

    static BigInt pow10(long long n) {
        if (n <= 0) return BigInt(1);
        BigInt res;
        int fullLimbs = n / WIDTH;
        int rem = n % WIDTH;
        res.d.assign(fullLimbs + 1, 0);
        int p = 1;
        for (int i = 0; i < rem; ++i) p *= 10;
        res.d.back() = p;
        return res;
    }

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

    std::string toString() const {
        if (isZero()) return "0";
        std::ostringstream oss;
        if (sign == -1) oss << '-';
        oss << d.back();
        for (int i = (int)d.size() - 2; i >= 0; --i)
            oss << std::setw(WIDTH) << std::setfill('0') << d[i];
        return oss.str();
    }
};

// ==========================================
// 2. Arbitrary-Precision Decimal Float
//    Represents: mantissa * 10^exp
// ==========================================
struct BigFloat {
    // Number of fractional digits kept during division (increase anytime if needed)
    static inline int PRECISION = 60;

    BigInt mantissa;
    long long exp = 0;

    BigFloat() = default;
    BigFloat(long long v) : mantissa(v), exp(0) { normalize(); }
    BigFloat(int v) : mantissa(v), exp(0) { normalize(); }
    BigFloat(double v) {
        std::ostringstream oss;
        oss << std::setprecision(17) << v;
        read(oss.str());
    }
    BigFloat(const char* s) { read(s); }
    BigFloat(const std::string& s) { read(s); }
    BigFloat(BigInt m, long long e) : mantissa(std::move(m)), exp(e) { normalize(); }

    // Strips trailing base-10 zeros from mantissa and adjusts exponent
    void normalize() {
        if (mantissa.isZero()) {
            exp = 0;
            return;
        }
        // Strip full 9-digit limbs of zeros fast
        size_t zeroLimbs = 0;
        while (zeroLimbs < mantissa.d.size() && mantissa.d[zeroLimbs] == 0) {
            ++zeroLimbs;
        }
        if (zeroLimbs > 0) {
            mantissa.d.erase(mantissa.d.begin(), mantissa.d.begin() + zeroLimbs);
            exp += static_cast<long long>(zeroLimbs) * BigInt::WIDTH;
        }
        // Strip remaining trailing zeros in lowest limb
        int trailing = 0;
        int low = mantissa.d[0];
        while (low > 0 && low % 10 == 0) {
            low /= 10;
            ++trailing;
        }
        if (trailing > 0) {
            int div = 1;
            for (int i = 0; i < trailing; ++i) div *= 10;
            mantissa = mantissa.divSmall(div);
            exp += trailing;
        }
    }

    BigFloat operator-() const { return BigFloat(-mantissa, exp); }
    BigFloat operator+() const { return *this; }
    BigFloat abs() const { return BigFloat(mantissa.abs(), exp); }

    // Align two BigFloats to the smaller exponent for exact +/- and comparisons
    static std::pair<BigInt, BigInt> align(const BigFloat& a, const BigFloat& b, long long& minExp) {
        minExp = std::min(a.exp, b.exp);
        BigInt ma = a.mantissa * BigInt::pow10(a.exp - minExp);
        BigInt mb = b.mantissa * BigInt::pow10(b.exp - minExp);
        return {ma, mb};
    }

    // Symmetric Comparisons
    friend bool operator==(const BigFloat& a, const BigFloat& b) {
        return a.mantissa == b.mantissa && a.exp == b.exp;
    }
    friend bool operator!=(const BigFloat& a, const BigFloat& b) { return !(a == b); }
    friend bool operator<(const BigFloat& a, const BigFloat& b) {
        if (a.mantissa.sign != b.mantissa.sign) return a.mantissa.sign < b.mantissa.sign;
        if (a.mantissa.isZero() && b.mantissa.isZero()) return false;
        long long minExp;
        auto [ma, mb] = align(a, b, minExp);
        return ma < mb;
    }
    friend bool operator>(const BigFloat& a, const BigFloat& b) { return b < a; }
    friend bool operator<=(const BigFloat& a, const BigFloat& b) { return !(b < a); }
    friend bool operator>=(const BigFloat& a, const BigFloat& b) { return !(a < b); }

    // Symmetric Arithmetic (+, -, *, /)
    friend BigFloat operator+(const BigFloat& a, const BigFloat& b) {
        if (a.mantissa.isZero()) return b;
        if (b.mantissa.isZero()) return a;
        long long minExp;
        auto [ma, mb] = align(a, b, minExp);
        return BigFloat(ma + mb, minExp);
    }

Use code with caution.
friend BigFloat operator-(const BigFloat& a, const BigFloat& b) {
return a + (-b);
}
friend BigFloat operator*(const BigFloat& a, const BigFloat& b) {
if (a.mantissa.isZero() || b.mantissa.isZero()) return BigFloat(0);
return BigFloat(a.mantissa * b.mantissa, a.exp + b.exp);
}
friend BigFloat operator/(const BigFloat& a, const BigFloat& b) {
if (b.mantissa.isZero()) throw std::runtime_error("BigFloat: division by zero");
if (a.mantissa.isZero()) return BigFloat(0);
// Scale numerator so quotient has at least PRECISION fractional digits
long long shift = PRECISION + std::max(0LL, a.exp - b.exp);
BigInt scaledNum = a.mantissa * BigInt::pow10(shift);
BigInt q = scaledNum / b.mantissa;
return BigFloat(q, a.exp - b.exp - shift);
}
// Compound Assignments
BigFloat& operator+=(const BigFloat& o) { return *this = *this + o; }
BigFloat& operator-=(const BigFloat& o) { return *this = this - o; }
BigFloat& operator=(const BigFloat& o) { return *this = *this * o; }
BigFloat& operator/=(const BigFloat& o) { return *this = *this / o; }
// Parsing (Supports standard decimals and scientific notation like "1.23e-45")
void read(const std::string& s) {
std::string str = s;
long long sciExp = 0;
size_t ePos = str.find_first_of("eE");
if (ePos != std::string::npos) {
sciExp = std::stoll(str.substr(ePos + 1));
str = str.substr(0, ePos);
}
int sign = 1;
size_t pos = 0;
while (pos < str.size() && (str[pos] == '-' || str[pos] == '+')) {
if (str[pos] == '-') sign = -sign;
++pos;
}
str = str.substr(pos);
size_t dotPos = str.find('.');
std::string digits;
long long fracDigits = 0;
if (dotPos == std::string::npos) {
digits = str;
} else {
digits = str.substr(0, dotPos) + str.substr(dotPos + 1);
fracDigits = static_cast(str.size() - dotPos - 1);
}
mantissa.read(digits);
if (!mantissa.isZero()) mantissa.sign = sign;
exp = sciExp - fracDigits;
normalize();
}
// Convert to exact decimal string (without scientific notation)
std::string toString(int maxDecimals = -1) const {
if (mantissa.isZero()) return "0";
bool neg = (mantissa.sign == -1);
std::string raw = mantissa.abs().toString();
std::string result;
if (exp >= 0) {
result = raw + std::string(exp, '0');
} else {
long long fracLen = -exp;
if ((long long)raw.size() <= fracLen) {
result = "0." + std::string(fracLen - raw.size(), '0') + raw;
} else {
size_t split = raw.size() - fracLen;
result = raw.substr(0, split) + "." + raw.substr(split);
}
}
if (maxDecimals >= 0) {
size_t dot = result.find('.');
if (dot != std::string::npos) {
if (maxDecimals == 0) {
result = result.substr(0, dot);
} else if (result.size() > dot + 1 + maxDecimals) {
result = result.substr(0, dot + 1 + maxDecimals);
}
}
}
return (neg ? "-" : "") + result;
}
friend std::istream& operator>>(std::istream& in, BigFloat& v) {
std::string s;
in >> s;
v.read(s);
return in;
}
friend std::ostream& operator<<(std::ostream& out, const BigFloat& v) {
return out << v.toString();
}
};
