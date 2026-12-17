#include "BoundedValue.h"

#include <algorithm>
#include <stdexcept>

BoundedValue::BoundedValue(int maximum, int current)
	: maximum_(maximum), current_(current) {
	if (maximum < 0) {
		throw std::invalid_argument("Максимум не может быть отрицательным");
	}
	if (current < 0 || current > maximum) {
		throw std::invalid_argument(
			"Текущее значение должно быть в диапазоне [0, максимум]");
	}
}

BoundedValue::BoundedValue(int maximum)
	: BoundedValue(maximum, maximum) {}

int BoundedValue::GetCurrent() const {
	return current_;
}

int BoundedValue::GetMaximum() const {
	return maximum_;
}

bool BoundedValue::IsEmpty() const {
	return current_ == 0;
}

bool BoundedValue::IsFull() const {
	return current_ == maximum_;
}

void BoundedValue::Increase(int amount) {
	if (amount < 0) {
		throw std::invalid_argument(
			"Увеличивать можно только на неотрицательное число");
	}

	int freeSpace = maximum_ - current_;
	current_ = (amount >= freeSpace)
		? maximum_
		: current_ + amount;
}

void BoundedValue::Decrease(int amount) {
	if (amount < 0) {
		throw std::invalid_argument(
			"Уменьшать можно только на неотрицательное число");
	}

	current_ = (amount >= current_)
		? 0
		: current_ - amount;
}

void BoundedValue::SetMaximum(int newMaximum) {
	if (newMaximum < 0) {
		throw std::invalid_argument(
			"Максимум не может быть отрицательным");
	}

	maximum_ = newMaximum;
	current_ = std::min(current_, maximum_);
}

bool BoundedValue::TrySpend(int amount) {
	if (amount < 0 || amount > current_) {
		return false;
	}
	current_ -= amount;
	return true;
}
