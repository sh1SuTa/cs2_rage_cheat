#pragma once
#include <algorithm>
#include<cmath>
class vector2d
{
public:
	float x{}, y{};
};
class vector
{
public:
	float x{}, y{}, z{};
	vector() {

	}
	vector(const float x, const float y, const float z) {
		this->x = x;
		this->y = y;
		this->z = z;
	}
	__forceinline vector operator+(const vector& v) const { return vector(x + v.x, y + v.y, z + v.z); }

	__forceinline vector operator-(const vector& v) const { return vector(x - v.x, y - v.y, z - v.z); }

	__forceinline vector operator*(const vector& v) const { return vector(x * v.x, y * v.y, z * v.z); }

	__forceinline vector operator/(const vector& v) const { return vector(x / v.x, y / v.y, z / v.z); }

	__forceinline vector operator*(const float v) const { return vector(x * v, y * v, z * v); }

	__forceinline vector operator/(const float v) const { return vector(x / v, y / v, z / v); }
	// 长度平方（不 sqrt，用于比较距离）
	float length_squared() const {
		return x * x + y * y + z * z;
	}
	// 长度
	float length() const {
		return std::sqrt(length_squared());
	}
	vector normalized() const {
		float len = length();
		if (len < 1e-6f)   // 长度接近 0，返回零向量
			return { 0, 0, 0 };
		return { x / len, y / len, z / len };
	}
	
};
class vector4d
{
public:
	float x{}, y{}, z{}, w{};
};
class QAngle {
public:
	float pitch; //-89.0f, 89.0f
	float yaw;
	float roll;
	QAngle():pitch(0.f),yaw(0.f){}
	QAngle(float p, float y, float r)
		: pitch(std::clamp(p, -89.0f, 89.0f))
		, yaw(y)
		, roll(std::clamp(r, -50.0f, 50.0f)) {
	}
	
};