#include "int2048.h"

// ==========================================
// 实现部分
// ==========================================

namespace sjtu {

  const int BASE = 1000000000;
  const int BASE_DIGITS = 9;

// 删前导 0
void int2048::trim() {
  while (!mag.empty() && mag.back() == 0) {
    mag.pop_back();
  }
  if (mag.empty()) {
    sign = false;
  }
}

// 比绝对值
int int2048::mag_cmp(const std::vector<int> &a, const std::vector<int> &b) {
  if (a.size() != b.size()) {
    return a.size() < b.size() ? -1 : 1;
  }
  for (int i = (int)a.size() - 1; i >= 0; i -- ) {
    if (a[i] != b[i]) {
      return a[i] < b[i] ? -1 : 1;
    }
  }
  return 0;
}

// 绝对值加
std::vector<int> int2048::mag_add(const std::vector<int> &a, const std::vector<int> &b) {
  const std::vector<int> &big = a.size() >= b.size() ? a : b;
  const std::vector<int> &sml = a.size() >= b.size() ? b : a;
  std::vector<int> c;
  c.reserve(big.size() + 1);
  long long carry = 0;
  for (size_t i = 0; i < sml.size(); i ++ ) {
    long long s = carry + big[i] + sml[i];
    if (s >= BASE) {
      c.push_back((int)(s - BASE));
      carry = 1;
    } else {
      c.push_back((int)s);
      carry = 0;
    }
  }
  for (size_t i = sml.size(); i < big.size(); i ++ ) {
    long long s = carry + big[i];
    if (s >= BASE) {
      c.push_back((int)(s - BASE));
      carry = 1;
    } else {
      c.push_back((int)s);
      carry = 0;
    }
  }
  if (carry) c.push_back(1);
  return c;
}

// 绝对值减，要求 a >= b
std::vector<int> int2048::mag_sub(const std::vector<int> &a, const std::vector<int> &b) {
  std::vector<int> c(a.size());
  long long borrow = 0;
  for (size_t i = 0; i < a.size(); i ++ ) {
    long long s = (long long)a[i] - borrow - (i < b.size() ? b[i] : 0);
    if (s < 0) {
      s += BASE;
      borrow = 1;
    } else {
      borrow = 0;
    }
    c[i] = (int)s;
  }
  while (!c.empty() && c.back() == 0) {
    c.pop_back();
  }
  return c;
}

// 构造函数
int2048::int2048() : sign(false) {}

int2048::int2048(long long x) : sign(false) {
  unsigned long long ux;
  if (x < 0) {
    sign = true;
    ux = (unsigned long long)(-(x + 1)) + 1ULL;
  } else {
    ux = (unsigned long long)x;
  }
  while (ux) {
    mag.push_back((int)(ux % BASE));
    ux /= BASE;
  }
}

int2048::int2048(const std::string &s) {
  read(s);
}

int2048::int2048(const int2048 &other) : sign(other.sign), mag(other.mag) {}

int2048::int2048(int2048 &&other) noexcept : sign(other.sign), mag(std::move(other.mag)) {
  other.sign = false;
}

// 输入输出
void int2048::read(const std::string &s) {
  mag.clear();
  sign = false;
  const int n = (int)s.size();
  int i = 0;
  if (n == 0) {
    return;
  }
  if (s[0] == '-') {
    sign = true;
    i = 1;
  } else if (s[0] == '+') {
    i = 1;
  }
  while (i < n && s[i] == '0') i ++ ;
  if (i == n) {
    sign = false;
    return;
  }
  mag.reserve((n - i + BASE_DIGITS - 1) / BASE_DIGITS);
  int end = n;
  while (end > i) {
    int start = end - BASE_DIGITS;
    if (start < i) start = i;
    int val = 0;
    for (int k = start; k < end; k ++ ) {
      val = val * 10 + (s[k] - '0');
    }
    mag.push_back(val);
    end = start;
  }
}

void int2048::print() const {
  if (mag.empty()) {
    putchar('0');
    return;
  }
  if (sign) putchar('-');
  std::printf("%d", mag.back());
  for (int i = (int)mag.size() - 2; i >= 0; i -- ) {
    std::printf("%09d", mag[i]);
  }
}

// 加减法
int2048 &int2048::add_signed(const int2048 &rhs, bool negate_rhs) {
  bool rhs_sign = rhs.sign;
  if (!rhs.mag.empty() && negate_rhs) {
    rhs_sign = !rhs_sign;
  }
  if (rhs.mag.empty()) {
    rhs_sign = false;
  }
  if (sign == rhs_sign) {
    mag = mag_add(mag, rhs.mag);
  } else {
    int op = mag_cmp(mag, rhs.mag);
    if (op == 0) {
      mag.clear();
      sign = false;
    } else if(op > 0) {
      mag = mag_sub(mag, rhs.mag);
    } else {
      mag = mag_sub(rhs.mag, mag);
      sign = rhs_sign;
    }
  }
  trim();
  return *this;
}

int2048 &int2048::add(const int2048 &rhs) {
  return add_signed(rhs, false);
}
int2048 &int2048::minus(const int2048 &rhs) {
  return add_signed(rhs, true);
}

int2048 add(int2048 a, const int2048 &b) {
  a += b; return a;
}
int2048 minus(int2048 a, const int2048 &b) {
  a -= b; return a;
}

// 一元运算符
int2048 int2048::operator+() const {
  return *this;
}
int2048 int2048::operator-() const {
  int2048 ret(*this);
  if (!ret.mag.empty()) ret.sign = !ret.sign;
  return ret;
}

// 赋值
int2048 &int2048::operator=(const int2048 &other) {
  if(this != &other) {
    sign = other.sign;
    mag = other.mag;
  }
  return *this;
}

int2048 &int2048::operator=(int2048 &&other) noexcept {
  if (this != &other) {
    sign = other.sign;
    mag = std::move(other.mag);
    other.sign = false;
  }
  return *this;
}

// 加减运算符
int2048 &int2048::operator+=(const int2048 &rhs) {
  return add(rhs);
}
int2048 operator+(int2048 a, const int2048 &b) {
  a += b; return a;
}
int2048 &int2048::operator-=(const int2048 &rhs) {
  return minus(rhs);
}
int2048 operator-(int2048 a, const int2048 &b) {
  a -= b; return a;
}

// 输入输出流
std::istream &operator>>(std::istream &is, int2048 &x) {
  std::string s;
  if (is >> s) {
    x.read(s);
  }
  return is;
}

std::ostream &operator<<(std::ostream &os, const int2048 &x) {
  if (x.mag.empty()) {
    os << '0';
    return os;
  }
  if (x.sign) os << '-';
  os << x.mag.back();
  for (int i = (int)x.mag.size() - 2; i >= 0; i -- ) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%09d", x.mag[i]);
    os << buf;
  }
  return os;
}

// 比较
bool operator==(const int2048 &a, const int2048 &b) {
  return a.sign == b.sign && a.mag == b.mag;
}
bool operator!=(const int2048 &a, const int2048 &b) {
  return !(a == b);
}
bool operator<(const int2048 &a, const int2048 &b) {
  if (a.sign != b.sign) {
    return a.sign;
  }
  int op = int2048::mag_cmp(a.mag, b.mag);
  return a.sign ? op > 0 : op < 0;
}
bool operator>(const int2048 &a, const int2048 &b) {
  return b < a;
}
bool operator<=(const int2048 &a, const int2048 &b) {
  return !(b < a);
}
bool operator>=(const int2048 &a, const int2048 &b) {
  return !(a < b);
}

// 乘法
std::vector<int> int2048::mag_mul_native(const std::vector<int> &a, const std::vector<int> &b) {
  if (a.empty() || b.empty()) return std::vector<int>();
  std::vector<int> c(a.size() + b.size(), 0);
  for (size_t i = 0; i < a.size(); i ++ ) {
    long long carry = 0;
    for (size_t j = 0; j < b.size(); j ++ ) {
      long long cur = (long long)a[i] * b[j] + carry + c[i + j];
      c[i + j] = cur % BASE;
      carry = cur / BASE;
    }
    c[i + b.size()] = (int)carry;
  }
  while (!c.empty() && c.back() == 0) {
    c.pop_back();
  }
  return c;
}

const unsigned NTT_P1 = 998244353u;
const unsigned NTT_P2 = 1004535809u;
const unsigned NTT_P3 = 469762049u;
const unsigned NTT_G  = 3u;

unsigned long long ntt_pow(unsigned long long a, unsigned long long e, unsigned long long mod) {
    unsigned long long res = 1 % mod;
    for ( ; e; e >>= 1) {
        if (e & 1) res = res * a % mod;
        a = a * a % mod;
    }
    return res;
}

void ntt(std::vector<unsigned> &a, bool invert, unsigned mod, unsigned root) {
    int n = (int)a.size();
    for (int i = 1, j = 0; i < n; i ++ ) {
        int bit = n >> 1;
        for ( ; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) {
            std::swap(a[i], a[j]);
        }
    }

    for (int len = 2; len <= n; len <<= 1) {
        unsigned long long e = (unsigned long long)(mod - 1) / len;
        if (invert) e = (unsigned long long)(mod - 1) - e;
        unsigned long long wlen = ntt_pow(root, e, mod);
        int half = len >> 1;
        for (int i = 0; i < n; i += len) {
            unsigned long long w = 1;
            for (int j = 0; j < half; j ++ ) {
                unsigned long long u = a[i + j];
                unsigned long long v = w * a[i + j + half] % mod;
                unsigned long long x = u + v;
                if (x >= mod) x -= mod;
                unsigned long long y = u + mod - v;
                if (y >= mod) y -= mod;

                a[i + j] = (unsigned)x;
                a[i + j + half] = (unsigned)y;

                w = w * wlen % mod;
            }
        }
    }

    if (invert) {
        unsigned long long inv_n = ntt_pow(n, mod - 2, mod);
        for (int i = 0; i < n; i ++ ) {
            a[i] = (unsigned)((unsigned long long)a[i] * inv_n % mod);
        }
    }
}

std::vector<unsigned> convolution(const std::vector<int> &a, const std::vector<int> &b, unsigned mod, unsigned root) {
    int n = (int)a.size(), m = (int)b.size();
    int len = 1;
    while (len < n + m - 1) len <<= 1;
    
    std::vector<unsigned> fa(len, 0), fb(len, 0);
    for (int i = 0; i < n; i ++ ) fa[i] = (unsigned)a[i];
    for (int i = 0; i < m; i ++ ) fb[i] = (unsigned)b[i];
    ntt(fa, false, mod, root);
    ntt(fb, false, mod, root);
    for (int i = 0; i < len; i ++ ) {
        fa[i] = (unsigned)((unsigned long long)fa[i] * fb[i] % mod);
    }
    ntt(fa, true, mod, root);
    fa.resize(n + m - 1);
    return fa;
}

std::vector<int> int2048::mag_mul_ntt(const std::vector<int> &a, const std::vector<int> &b) {
    if (a.empty() || b.empty()) return {};
    int n = (int)a.size();
    int m = (int)b.size();
    int need = n + m - 1, len = 1;
    while (len < need) len <<= 1;
    
    std::vector<unsigned> c1 = convolution(a, b, NTT_P1, NTT_G);
    std::vector<unsigned> c2 = convolution(a, b, NTT_P2, NTT_G);
    std::vector<unsigned> c3 = convolution(a, b, NTT_P3, NTT_G);

    static const unsigned long long P12 = (unsigned long long)NTT_P1 * NTT_P2;
    static const unsigned long long INV_P1 = ntt_pow(NTT_P1 % NTT_P2, NTT_P2 - 2, NTT_P2);
    static const unsigned long long INV_P12 = ntt_pow(P12 % NTT_P3, NTT_P3 - 2, NTT_P3);

    std::vector<int> res;
    res.reserve(need + 4);
    __int128 carry = 0;
    for (int k = 0; k < need; k ++ ) {
        unsigned long long r1 = c1[k];
        unsigned long long r2 = c2[k];
        unsigned long long r3 = c3[k];

        unsigned long long t1 = (r2 + NTT_P2 - r1 % NTT_P2) % NTT_P2 * INV_P1 % NTT_P2;
        unsigned long long x12 = (r1 % NTT_P3 + (t1 % NTT_P3) * (NTT_P1 % NTT_P3) % NTT_P3) % NTT_P3;
        unsigned long long t2 = (r3 + NTT_P3 - x12) % NTT_P3 * INV_P12 % NTT_P3;
        __int128 x = (__int128)r1 + (__int128)t1 * NTT_P1 + (__int128)t2 * P12;
        __int128 s = x + carry;
        res.push_back((int)(s % BASE));
        carry = s / BASE; 
    }
    while (carry > 0) {
        res.push_back((int)(carry % BASE));
        carry /= BASE;
    }
    return res;
}

std::vector<int> int2048::mag_mul(const std::vector<int> &a, const std::vector<int> &b) {
    if (a.empty() || b.empty()) return std::vector<int>();
    size_t tp = a.size() < b.size() ? a.size() : b.size();
    if (tp <= 32 || a.size() * b.size() <= 5000000) {
      return mag_mul_native(a, b);
    }
    return mag_mul_ntt(a, b);
}

int2048 &int2048::operator*=(const int2048 &rhs) {
  bool res_sign = sign ^ rhs.sign;
  mag = mag_mul(mag, rhs.mag);
  sign = res_sign;
  trim();
  return *this;
}

int2048 operator*(int2048 a, const int2048 &b) {
  a *= b; return a;
}

// 除法
void int2048::mag_divmod_native(const std::vector<int> &a, const std::vector<int> &b, std::vector<int> &q, std::vector<int> &r) {
  if (a.size() < b.size()) {
    q.clear();
    r = a;
    return;
  }
  q.assign(a.size() - b.size() + 1, 0);
  r.clear();
  for (int i = (int)a.size() - 1; i >= 0; i -- ) {
    r.insert(r.begin(), a[i]);
    while (!r.empty() && r.back() == 0) r.pop_back();
    
    if (mag_cmp(r, b) >= 0) {
      int low = 1, high = BASE - 1, best = 0;
      while (low <= high) {
        int mid = low + (high - low) / 2;
        std::vector<int> t(b.size(), 0);
        long long carry = 0;
        for (size_t j = 0; j < b.size(); j ++ ) {
          long long cur = (long long)b[j] * mid + carry;
          t[j] = cur % BASE;
          carry = cur / BASE;
        }
        if (carry) t.push_back((int)carry);
        
        if (mag_cmp(r, t) >= 0) {
          best = mid;
          low = mid + 1;
        } else {
          high = mid - 1;
        }
      }
      q[i] = best;
      std::vector<int> t(b.size(), 0);
      long long carry = 0;
      for (size_t j = 0; j < b.size(); j ++ ) {
        long long cur = (long long)b[j] * best + carry;
        t[j] = cur % BASE;
        carry = cur / BASE;
      }
      if (carry) t.push_back((int)carry);
      r = mag_sub(r, t);
    }
  }
  while (!q.empty() && q.back() == 0) q.pop_back();
}

std::vector<int> vec_shift_left(const std::vector<int> &a, int k) {
  if (a.empty()) return {};
  std::vector<int> c(k, 0);
  c.insert(c.end(), a.begin(), a.end());
  return c;
}

std::vector<int> vec_shift_right(const std::vector<int> &a, int k) {
  if (k >= (int)a.size()) return {};
  return std::vector<int>(a.begin() + k, a.end());
}

std::vector<int> int2048::newton_step(const std::vector<int> &b, const std::vector<int> &x, int p) {
  int m = (int)b.size();
  int q = (m < 2 * p + 1) ? m : (2 * p + 1);
  std::vector<int> b_high(b.end() - q, b.end());
  std::vector<int> xx = mag_mul(x, x);
  std::vector<int> bxx = mag_mul(b_high, xx);
  std::vector<int> high = vec_shift_right(bxx, q - 1);
  std::vector<int> shifted = vec_shift_left(x, p);
  std::vector<int> two = mag_add(shifted, shifted);
  if (mag_cmp(high, two) > 0) {
    return {};
  }
  return mag_sub(two, high);
}

std::vector<int> int2048::mag_inv(const std::vector<int> &b, int S, int t) {
  int m = (int)b.size();
  int L = S - m + 1;
  if (t > L) t = L;

  std::vector<int> bh = vec_shift_right(b, m - t);

  std::vector<int> num(2 * t, 0);
  num[2 * t - 1] = 1;
  std::vector<int> q0, r0;
  mag_divmod_native(num, bh, q0, r0);
  std::vector<int> x = q0;
  int p = t;

  const int GUARD = 128;

  while (p < L + GUARD) {
    x = newton_step(b, x, p);
    if (x.empty()) {
      return {};
    }
    p <<= 1;
  }

  std::vector<int> R = vec_shift_right(x, p - L);
  if (R.empty()) {
    return {};
  }

  std::vector<int> pBASE(S + 1, 0);
  pBASE[S] = 1;

  std::vector<int> bR = mag_mul(b, R);
  std::vector<int> one(1, 1);

  int guard = 0;

  while (mag_cmp(bR, pBASE) > 0) {
    R = mag_sub(R, one);
    bR = mag_sub(bR, b);
    if ( ++ guard > 1000) return {};
  }

  while (true) {
    std::vector<int> nxt = mag_add(bR, b);
    if (mag_cmp(nxt, pBASE) > 0) break;
    R = mag_add(R, one);
    bR = nxt;
    if ( ++ guard > 2000) return {};
  }

  return R;
}

std::vector<int> vec_mul_small(const std::vector<int> &a, int k) {
  if (a.empty() || k == 0) return {};
  std::vector<int> c(a.size() + 1);
  long long carry = 0;
  for (size_t i = 0; i < a.size(); i ++ ) {
    long long s = carry + (long long)a[i] * k;
    c[i] = (int)(s % BASE);
    carry = s / BASE;
  }
  if(carry) {
    c[a.size()] = (int)carry;
  }
  while (!c.empty() && c.back() == 0) c.pop_back();
  return c;
}

void int2048::mag_divmod(const std::vector<int> &a, const std::vector<int> &b, std::vector<int> &q, std::vector<int> &r) {
  if (a.size() < b.size()) {
    q.clear();
    r = a;
    return;
  }
  
  int n = (int)a.size(), m = (int)b.size();

  if (m <= 128) {
    mag_divmod_native(a, b, q, r);
    return;
  }

  if (n == m) {
    int low = 0, high = BASE - 1, best = 0;
    while (low <= high) {
      int mid = low + (high - low) / 2;
      std::vector<int> t = vec_mul_small(b, mid);
      if (mag_cmp(t, a) <= 0) {
        best = mid;
        low = mid + 1;
      } else {
        high = mid - 1;
      }
    }
    if (best == 0) q.clear();
    else q.assign(1, best);
    r = mag_sub(a, vec_mul_small(b, best));
    return;
  }

  int S = n + m, t = m < 1024 ? m : 1024;
  std::vector<int> R = mag_inv(b, S, t);
  std::vector<int> aR = mag_mul(a, R);
  std::vector<int> q0 = vec_shift_right(aR, S);
  if (q0.empty()) {
    mag_divmod_native(a, b, q, r);
    return;
  }
  
  std::vector<int> qb = mag_mul(q0, b);
  std::vector<int> one(1, 1);
  int guard = 0;

  while (mag_cmp(qb, a) > 0) {
    if (q0.empty()) {
      break;
    }
    q0 = mag_sub(q0, one);
    qb = mag_sub(qb, b);
    if ( ++ guard > 1000) {
      mag_divmod_native(a, b, q, r);
      return;
    }
  }

  while (true) {
    std::vector<int> nxt = mag_add(qb, b);
    if (mag_cmp(nxt, a) > 0) {
      break;
    }
    q0 = mag_add(q0, one);
    qb = mag_add(qb, b);
    if ( ++ guard > 2000) {
      mag_divmod_native(a, b, q, r);
      return;
    }
  }
  r = mag_sub(a, qb);
  q = q0;
}

int2048 &int2048::operator/=(const int2048 &rhs) {
  if (rhs.mag.empty()) return *this;
  std::vector<int> q, r;
  mag_divmod(mag, rhs.mag, q, r);
  bool res_sign = sign ^ rhs.sign;
  if (res_sign && !r.empty()) {
    std::vector<int> one(1, 1);
    q = mag_add(q, one);
  }
  mag = q;
  sign = res_sign;
  trim();
  return *this;
}

int2048 operator/(int2048 a, const int2048 &b) {
  a /= b; return a;
}

// 取模
int2048 &int2048::operator%=(const int2048 &rhs) {
  if (rhs.mag.empty()) return *this;
  // int2048 q = *this;
  // q /= rhs;
  // q *= rhs;
  // *this -= q;
  std::vector<int> q, r;
  mag_divmod(mag, rhs.mag, q, r);
  bool res_sign = sign ^ rhs.sign;
  if (res_sign && !r.empty()) {
    r = mag_sub(rhs.mag, r);
  }
  mag = r;
  sign = rhs.sign;
  trim();
  return *this;
}

int2048 operator%(int2048 a, const int2048 &b) {
  a %= b; return a;
}

} // namespace sjtu