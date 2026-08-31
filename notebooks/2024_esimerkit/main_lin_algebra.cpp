#include <stdio.h>
#include <mikroplot/window.h>
#include <cmath>

namespace game_math {

	// map([]) -> []
	template<typename VectorType>
	auto map(size_t N, auto func) {
		VectorType result;
		for (size_t n = 0; n < N; ++n) {
			result.push_back(func(n));
		}
		return result;
	}

	// fold([]) -> S
	template<typename ScalarType>
	auto fold(const auto& vec, auto func) {
		ScalarType res = vec[0];
		for (size_t i = 1; i < vec.size(); ++i) {
			res = func(res, vec[i]);
		}
		return res;
	}

	
	template<typename VectorType>
	auto add(const VectorType& a, const VectorType& b) {
		assert(a.size() == b.size());
		return map<VectorType>(a.size(), [&](auto n) {
			return a[n] + b[n];
		});
	}

	template<typename VectorType>
	auto sub(const VectorType& a, const VectorType& b) {
		assert(a.size() == b.size());
		return map<VectorType>(a.size(), [&](auto n) {
			return a[n] - b[n];
		});
	}

	// vektorin komponenteittain tapahtuva kertolasku
	template<typename VectorType>
	auto mul(const VectorType& a, const VectorType& b) {
		assert(a.size() == b.size());
		return map<VectorType>(a.size(), [&](auto n) {
			return a[n] * b[n];
		});
	}

	// vektorin ja skalaarin kertolasku
	template<typename VectorType>
	auto mul(const VectorType& v, const auto& s) {
		return map<VectorType>(v.size(), [&](auto n) {
			return v[n] * s;
		});
	}

	template<typename VectorType>
	auto mul(const auto& s, const VectorType& v) {
		return mul<VectorType>(v,s);
	}

	// pistetulo
	/*template<typename ScalarType>
	ScalarType dot(const auto& a, const auto& b) {
		ScalarType res = 0;
		for (size_t n = 0; n < a.size(); ++n) {
			res += a[n] * b[n];
		}
		return res;
	}*/

	template<typename ScalarType>
	ScalarType dot(const auto& a, const auto& b) {
		// return a[0]*b[0] + a[1]*b[1] + a[2]*b[2] + ...
		return fold<ScalarType>(mul(a, b), [](auto a, auto b) {
			return a + b;
		});
	}

	template<typename ScalarType>
	ScalarType length(const auto& v) {
		return std::sqrt(dot<ScalarType>(v,v));
	}

	template<typename ScalarType, typename VectorType>
	auto normalize(const VectorType& v) {
		return mul<VectorType>(v, 1.0f/length<ScalarType>(v));
	}

	std::string to_string(const auto& v) {
		std::string res = "<";
		for (size_t i = 0; i < v.size(); ++i) {
			res += std::to_string(v[i]) + ", ";
		}
		res.pop_back();
		res.pop_back();
		return res + ">";
	}

	typedef std::vector< std::vector<float> > Matrix;

	auto identity(size_t N) {
		Matrix mat;
		mat.resize(N);
		for (size_t y = 0; y < N; ++y) {
			for (size_t x = 0; x < N; ++x) {
				if (x==y) {
					mat[y].push_back(1);
				} else {
					mat[y].push_back(0);
				}
			}
		}
		return mat;
	}

	std::string to_string(const Matrix& m) {
		std::string res;
		for (size_t y = 0; y < m.size(); ++y) {
			res += to_string(m[y]) + "\n";
		}
		return res;
	}

	// Skaalausmatriisi
	auto scaling(const auto& scaleFactors) {
		Matrix mat;
		auto N = scaleFactors.size() + 1;
		mat.resize(N);
		for (size_t y = 0; y < N; ++y) {
			for (size_t x = 0; x < N; ++x) {
				if (x == y) {
					if (x < scaleFactors.size()) {
						mat[y].push_back(scaleFactors[x]);
					} else {
						mat[y].push_back(1);
					}
				} else {
					mat[y].push_back(0);
				}
			}
		}

		return mat;
	}

	// Translaatio, eli siirtomatriisi
	auto translation(const auto& position) {
		auto N = position.size() + 1;
		auto mat = identity(N);
		size_t lastRow = N - 1;
		for (size_t i = 0; i < position.size(); ++i) {
			mat[lastRow][i] = position[i];
		}
		return mat;
	}

	// Z-akselin ymp�ri tapahtuva rotaaatio:
	auto rotationZ(float angle) {
		return Matrix{
			{std::cos(angle), -std::sin(angle), 0, 0},
			{std::sin(angle),  std::cos(angle),  0, 0},
			{0, 0, 1, 0},
			{0, 0, 0, 1},
		};
	}

	// TODO: x-akselin ymp�ri tapahtuva rotaaatio:
	// TODO: y-akselin ymp�ri tapahtuva rotaaatio:


	auto zero(size_t N) {
		Matrix res;
		res.resize(N);
		for (size_t y = 0; y < N; ++y) {
			res[y].resize(N, 0);
		}
		return res;
	}

	// Plaauttaa yhden sarakkeen matriisista
	auto col(const Matrix& m, size_t colNum) {
		std::vector<float> col;
		for (size_t y = 0; y < m.size(); ++y) {
			col.push_back(m[y][colNum]);
		}
		return col;
	}

	// mat*mat -> mat
	auto mul(const Matrix& a, const Matrix& b) {
		assert(a.size() == b[0].size());
		assert(b.size() == a[0].size());
		Matrix res = zero(a.size());		
		for (auto y = 0; y < a.size(); ++y) {
			for (auto x = 0; x < b.size(); ++x) {
				res[y][x] = dot<float>(a[y], col(b, x));
			}
		}
		return res;
	}

	// mat*vec -> vec
	template<typename VectorType>
	auto mul(const Matrix& mat, const VectorType& vec) {
		assert(mat.size() == vec.size());
		assert(mat[0].size() == vec.size());
		return map<VectorType>(vec.size(), [&](auto y) {
			return dot<float>(vec, mat[y]);
		});
	}


}


// Mikropolot: https://github.com/Miceroy/mikroplot
int main() {

	typedef std::vector<float> VecType;

	VecType vecA = { 2, 3, 5, 1 };
	VecType vecB = { 4, 5, 6, 1 };

	using namespace game_math;

	printf("A = %s\n", to_string(vecA).c_str());
	printf("B = %s\n", to_string(vecB).c_str());
	printf("A+B = %s\n", to_string(add(vecA, vecB)).c_str());
	printf("A-B = %s\n", to_string(sub(vecA, vecB)).c_str());
	printf("A*B = %s\n", to_string(mul(vecA, vecB)).c_str());
	printf("A * 3 = %s\n", to_string(mul<VecType>(vecA, 3.0f)).c_str());
	printf("4 * B = %s\n", to_string(mul<VecType>(4.0f, vecB)).c_str());
	printf("dot(A,B) = %f\n", dot<float>(vecA, vecB) );
	printf("length(A) = %f\n", length<float>(vecA));
	printf("length(B) = %f\n", length<float>(vecB));
	printf("normalize(A) = %s\n", to_string(normalize<float>(vecA)).c_str());

	auto matA = identity(4);
	printf("matA = \n%s\n", to_string(matA).c_str());

	auto matScale = scaling(VecType{1, 2, 2.5});
	printf("matScale = \n%s\n", to_string(matScale).c_str());


	auto matScale2 = scaling(VecType{ 2.5, 4.5, 10.5 });
	printf("matScale2 = \n%s\n", to_string(matScale2).c_str());

	{
		auto vecRes = mul(matScale, vecA);
		printf("matScale*A = %s\n", to_string(vecRes).c_str());
	}

	{
		auto vecRes2 = mul(matScale2, vecA);
		printf("matScale2*A = %s\n", to_string(vecRes2).c_str());
	}

	{
		auto matScale3 = mul(matScale, matScale2);
		printf("matScale3 = \n%s\n", to_string(matScale3).c_str());
		auto vecRes3 = mul(matScale3, vecA);
		printf("(matScale*matScale2) * A = %s\n", to_string(vecRes3).c_str());
	}

	{
		auto matTranslate = translation(VecType{0, 0, 2});
		auto res = mul(matTranslate, VecType{ 0, 0, 0, 1 });
		printf("Translated point = %s\n", to_string(res).c_str());
	}

	{
		auto rotationMat = rotationZ(3.1415f*0.5f); // 90 astetta....
		VecType vec = {5, 0, 0, 1}; // x-akselin suuntainen 5:n mittainen vektori
		auto res = mul(rotationMat, vec);
		printf("Rotated point 90 degrees = %s\n", to_string(res).c_str());
	}

	{
		auto rotationMat = rotationZ(3.1415f * 0.25f); // 45 astetta....
		VecType vec = { 5, 0, 0, 1 }; // x-akselin suuntainen 5:n mittainen vektori
		auto res = mul(rotationMat, vec);
		printf("Rotated point 45 degrees = %s\n", to_string(res).c_str());
	}

	mikroplot::Window window(800, 800, "Linear algebra");
	while (false == window.shouldClose()) {
		window.setScreen(-10, 10, -10, 10);
		window.drawAxis();
		window.drawCircle({ 0,0 }, 3.0f);
		window.update();
	}
	return 0;
}