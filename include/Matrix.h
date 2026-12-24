#pragma once

#include <vector>

namespace fre {

// A time series of prices or returns.
using Vector = std::vector<double>;

// Rows represent bootstrap samples and columns represent event days.
using Matrix = std::vector<Vector>;

Vector operator-(Vector left, const Vector& right);
Vector& operator+=(Vector& left, const Vector& right);
Vector operator+(Vector left, const Vector& right);
Vector operator*(double factor, Vector values);

Matrix operator*(double factor, Matrix values);
Matrix operator-(Matrix values, const Vector& center);
Vector columnSum(const Matrix& values);
Vector square(Vector values);

} // namespace fre
