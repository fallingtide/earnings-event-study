#include "Matrix.h"

#include <stdexcept>
#include <utility>

using namespace std;

namespace fre {

// Vector operations follow the course HW12 example.
Vector& operator+=(Vector& left, const Vector& right) {
    if (left.size() != right.size()) throw invalid_argument("Vector sizes differ.");
    for (size_t i = 0; i < left.size(); ++i) left[i] += right[i];
    return left;
}

Vector operator-(Vector left, const Vector& right) {
    if (left.size() != right.size()) throw invalid_argument("Vector sizes differ.");
    for (size_t i = 0; i < left.size(); ++i) left[i] -= right[i];
    return left;
}

Vector operator*(double factor, Vector values) {
    for (double& value : values) value *= factor;
    return values;
}

Vector operator+(Vector left, const Vector& right) {
    left += right;
    return left;
}

Matrix operator*(double factor, Matrix values) {
    for (auto& row : values) row = factor * std::move(row);
    return values;
}

// Subtract the same event-day vector from each sample path.
Matrix operator-(Matrix values, const Vector& center) {
    for (auto& row : values) row = std::move(row) - center;
    return values;
}

// Sum along the sample dimension, keeping event-day columns.
Vector columnSum(const Matrix& values) {
    if (values.empty()) throw invalid_argument("Empty sample matrix.");
    Vector total(values.front().size(), 0.0);
    for (const auto& row : values) total += row;
    return total;
}

Vector square(Vector values) {
    for (double& value : values) value *= value;
    return values;
}

} // namespace fre
