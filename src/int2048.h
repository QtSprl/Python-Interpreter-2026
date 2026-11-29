#pragma once
#ifndef SJTU_BIGINTEGER
#define SJTU_BIGINTEGER

#include <complex>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <vector>

// 请不要使用 using namespace std;

namespace sjtu {

class int2048 {
private:
  bool sign;
  std::vector<int> mag;

  void trim();
  static int mag_cmp(const std::vector<int> &, const std::vector<int> &);
  static std::vector<int> mag_add(const std::vector<int> &, const std::vector<int> &);
  static std::vector<int> mag_sub(const std::vector<int> &, const std::vector<int> &);
  static std::vector<int> mag_mul_native(const std::vector<int> &, const std::vector<int> &);
  static std::vector<int> mag_mul_ntt(const std::vector<int> &, const std::vector<int> &);
  static std::vector<int> mag_mul(const std::vector<int> &, const std::vector<int> &);
  static void mag_divmod_native(const std::vector<int> &, const std::vector<int> &, std::vector<int> &, std::vector<int> &);
  static std::vector<int> newton_step(const std::vector<int> &, const std::vector<int> &, int);
  static void mag_divmod(const std::vector<int> &, const std::vector<int> &, std::vector<int> &, std::vector<int> &);
  static std::vector<int> mag_inv(const std::vector<int> &, int, int);
  int2048 &add_signed(const int2048 &rhs, bool negate_rhs);

public:
  // 构造函数
  int2048();
  int2048(long long);
  int2048(const std::string &);
  int2048(const int2048 &);
  int2048(int2048 &&) noexcept;
  ~int2048() = default;

  // ===================================
  // Integer1
  // ===================================

  // 读入一个大整数
  void read(const std::string &);
  // 输出储存的大整数，无需换行
  void print() const;

  // 加上一个大整数
  int2048 &add(const int2048 &);
  // 返回两个大整数之和
  friend int2048 add(int2048, const int2048 &);

  // 减去一个大整数
  int2048 &minus(const int2048 &);
  // 返回两个大整数之差
  friend int2048 minus(int2048, const int2048 &);

  // ===================================
  // Integer2
  // ===================================

  int2048 operator+() const;
  int2048 operator-() const;

  int2048 &operator=(const int2048 &);
  int2048 &operator=(int2048 &&) noexcept;

  int2048 &operator+=(const int2048 &);
  friend int2048 operator+(int2048, const int2048 &);

  int2048 &operator-=(const int2048 &);
  friend int2048 operator-(int2048, const int2048 &);

  int2048 &operator*=(const int2048 &);
  friend int2048 operator*(int2048, const int2048 &);

  int2048 &operator/=(const int2048 &);
  friend int2048 operator/(int2048, const int2048 &);

  int2048 &operator%=(const int2048 &);
  friend int2048 operator%(int2048, const int2048 &);

  friend std::istream &operator>>(std::istream &, int2048 &);
  friend std::ostream &operator<<(std::ostream &, const int2048 &);

  friend bool operator==(const int2048 &, const int2048 &);
  friend bool operator!=(const int2048 &, const int2048 &);
  friend bool operator<(const int2048 &, const int2048 &);
  friend bool operator>(const int2048 &, const int2048 &);
  friend bool operator<=(const int2048 &, const int2048 &);
  friend bool operator>=(const int2048 &, const int2048 &);
};
}

#endif