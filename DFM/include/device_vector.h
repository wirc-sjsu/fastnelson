#pragma once
#include <cstddef>

template <typename T> class device_vector
{
public:
	device_vector() = default;

	explicit device_vector(size_t size)
	{
		_size = size;
		_A = new T[_size];
#pragma acc enter data copyin(this) create(_A[0:_size])
	}

	explicit device_vector(size_t size, const T& value)
	{
		_size = size;
		_A = new T[_size];
		for (int i = 0; i < _size; ++i)
			_A[i] = value;
#pragma acc enter data copyin(this, _A[0:_size])
	}

	explicit device_vector(const device_vector& other)
	{
		_size = other._size;
		_A = new T[_size];
		for (int i = 0; i < _size; ++i)
			_A[i] = other._A[i];
#pragma acc enter data copyin(this, _A[0:_size])
	}

#pragma acc routine seq
	device_vector& operator=(const device_vector& rhs)
	{
		device_vector copy(rhs);
		copy.swap(*this);
		return *this;
	}

#pragma acc routine seq
	void fill(const T& val) const
	{
		for (int i = 0; i < _size; ++i)
			_A[i] = val;
	}

#pragma acc routine seq
	void swap(device_vector& rhs)
	{
		std::swap(rhs._A, _A);
		std::swap(rhs._size, _size);
	}

	~device_vector()
	{
#pragma acc exit data delete (this, _A[0:_size])
		delete[] _A;
		_A = nullptr;
		_size = 0;
	}

	void update_host()
	{
#pragma acc update self(_A[0:_size])
	}

	void update_device()
	{
#pragma acc update device(_A[0:_size])
	}

#pragma acc routine seq
	inline T& operator[](size_t idx) { return _A[idx]; }

#pragma acc routine seq
	inline T& operator[](size_t idx) const { return _A[idx]; }

#pragma acc routine seq
	size_t size() const { return _size; }

private:
	T* _A{ nullptr };
	size_t _size{ 0 };
};