#ifndef BOUNDED_VALUE_H
#define BOUNDED_VALUE_H

class BoundedValue {
public:
	BoundedValue(int maximum, int current);
	BoundedValue(int maximum);

	int GetCurrent() const;
	int GetMaximum() const;

	bool IsEmpty() const;
	bool IsFull() const;

	void Increase(int amount);
	void Decrease(int amount);
	bool TrySpend(int amount);
	void SetMaximum(int newMaximum);

private:
	int maximum_;
	int current_;
};

#endif
