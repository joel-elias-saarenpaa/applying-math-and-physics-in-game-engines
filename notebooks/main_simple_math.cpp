// Kun teette teht�v��, niin incluudaa header t3/my_math.h
//#include <my_math.h>
//#include <include/my_math.h>
#include <array>
#include <string>
#include <cmath> // sqrtf


namespace math {
	using vec2 = std::array<float, 2>;

	vec2 add(const vec2& lhs, const vec2& rhs) {
		vec2 result;

		// Tapa 1:
		// Eksplisiittisen indeksit:
		//result[0] = lhs[0] + rhs[0];
		//result[1] = lhs[1] + rhs[1];
		
		// Tai for loopilla n�in:
		for (size_t i = 0; i < lhs.size(); ++i) {
			result[i] = lhs[i] + rhs[i];
		}

		// Tai funktionaalisella map funktiolla n�in:
		/*return map(lhs.size(), [](auto i) {
			return lhs[i] + rhs[i];
		});*/
		return result;
	}

	// Skalaarilla kertominen:
	vec2 mul(float k, const vec2& v) {
		vec2 result;
		
		// n�in:
		//result[0] = k * v[0];
		//result[1] = k * v[1];

		// tai n�in:
		for (size_t i = 0; i < v.size(); ++i) {
			result[i] = k * v[i];
		}
		return result;
	}

	vec2 mul(const vec2& v, float k) {
		return mul(k, v);
	}

	float dot(const vec2& lhs, const vec2& rhs) {
		float result = 0;

		// Eksplisiittisesti indeksein:
		//result += lhs[0] * rhs[0];
		//result += lhs[1] * rhs[1];

		// N�in, jos vec2 on strukti:
		// return lhs.x*rhs.x + lhs.y*rhs.y ...

		// For luupilla:
		for (size_t i = 0; i < lhs.size(); ++i) {
			result += lhs[i] * rhs[i];
		}

		return result;
	}

	auto len(auto v) {
		return sqrtf(dot(v,v));
	}

	auto normalize(auto v) {
		auto vecLen = len(v);
		auto invVecLen = 1.0f / vecLen; // Jakolasku on k��nteisluvulla kertomista
		return mul(v, invVecLen);
		// Huom "K��nteinen neli�juuri" ja : https://en.wikipedia.org/wiki/Fast_inverse_square_root
		// x = dot(v, v)
		// invVecLen = 1.0f / sqrtf(x);

	}

	// t�st� template h�ss�kk� pois
	static inline std::string to_string(const auto& v) {
		std::string res = "<";
		for (size_t i = 0; i < v.size(); ++i) {
			res += std::to_string(v[i]) + " ";
		}
		if (res.size() > 0) {
			res.pop_back();
		}
		res += ">";
		return res;
	}



}

// funktiota testaava funktio
bool testFunction(auto unitUnderTest, auto lhs, auto rhs, auto result) {
	auto callResult = unitUnderTest(lhs, rhs);
	if (callResult == result) {
		printf("Test case passed!\n");
		return true;
	}
	printf("Test failed!\n");
	printf("  Expected result: %s\n", math::to_string(result).c_str());
	printf("  Got result: %s\n", math::to_string(callResult).c_str());
	return false;
}


int main() {
	printf("# Matematiikkakirjaston testiraportti\n\n");
	using namespace math;

	vec2 a = {3,0};
	vec2 b = {1,4};
	printf("a = %s\n", math::to_string(a).c_str());
	printf("b = %s\n", to_string(b).c_str());

	auto aPlusB = add(a,b);
	printf("a+b = %s\n", to_string(aPlusB).c_str());

	if (false == testFunction(math::add, vec2{ 3,0 }, vec2{ 1,4 }, vec2{ 4,4 })) {
		return -1;
	}
	if (false == testFunction(math::add, vec2{ -2,10000000 }, vec2{ -1,-100004 }, vec2{ -3, 9899996 })) {
		return -1;
	}

	vec2 a1 = { 3,4 }; // Tiedet��n, ett� t�m�n pituus on 5.

	if (len(a1) != 5.0f) {
		printf("Test failed!\n");
		return -1;
	}

	printf("Vector a1 = %s\n", to_string(a1).c_str());
	auto a1Normal = normalize(a1);
	if (len(a1Normal) != 1.0f) {
		printf("Vector normalization failed!\n");
		return -1;
	}
	printf("Vector a1 normalized = %s\n", to_string(a1Normal).c_str());
	
	//printf("Palauta negatiivinen arvo main funktiosta\n");
	//return -1;
	return 0; // pipeline passes now
}