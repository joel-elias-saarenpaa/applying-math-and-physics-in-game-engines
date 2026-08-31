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
			//mat[lastRow][i] = position[i];
			mat[i][lastRow] = position[i];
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

	void transform(auto& points, const auto& mat) {
		for (auto& point : points) {
			auto temp = mul(mat, point);
			point = temp;
		}
	}

} // End- namespace game_math


struct Box {
	std::vector<float> position; // Paikka
	std::vector<float> halfSize; // Puolikas koko
	float angle = 0.0f;			 // Kulma radiaaneissa
	std::shared_ptr<Box> m_parentBox = 0;	// Parent pointteri!

	auto getLocalTransform() const {
		auto matTrans = game_math::translation(position);
		auto matRot = game_math::rotationZ(angle);
		return game_math::mul(matTrans, matRot);
	}

	auto getWorldTransform() const {
		if (m_parentBox == 0) {
			return getLocalTransform(); // Rekursion loppuehto, ei parenttia.
		}
		// Muutoin lokaali matriisi yhdistettynä parentin world matriisiin:
		return game_math::mul(m_parentBox->getWorldTransform(), getLocalTransform());
	}

	// Palauttaa laatikon kärkipisteet: 4*2 floats
	std::vector< std::vector<float> > getVertices() const {
		// Homog koordinaatiston pisteet.
		std::vector< std::vector<float> > vertices = {
			{-halfSize[0], halfSize[1], 0, 1}, // vasen ylä
			{ halfSize[0], halfSize[1], 0, 1}, // oikea ylä
			{ halfSize[0],-halfSize[1], 0, 1}, // oikea ala
			{-halfSize[0],-halfSize[1], 0, 1}, // vasen ala
		};

		/*
		// TODO: Muunnos tähän
		auto matTrans = game_math::translation(position);
		auto matRot = game_math::rotationZ(angle);
#if 0
		game_math::transform(vertices, matRot);
		game_math::transform(vertices, matTrans);
#else
		game_math::transform(vertices, game_math::mul(matTrans,matRot));
#endif
*/
		
		game_math::transform(vertices, getWorldTransform());
		return vertices;
	}

	Box getAABB() const {
		float minX = std::numeric_limits<float>::infinity();
		float maxX = -std::numeric_limits<float>::infinity();
		float minY = std::numeric_limits<float>::infinity();
		float maxY = -std::numeric_limits<float>::infinity();

		for (const auto& vert : getVertices()) {
			if (vert[0] < minX) {
				minX = vert[0];
			}
			if (vert[0] > maxX) {
				maxX = vert[0];
			}
			if (vert[1] < minY) {
				minY = vert[1];
			}
			if (vert[1] > maxY) {
				maxY = vert[1];
			}
		}
		Box res;
		res.halfSize = { 0, 0};
		res.position = { 0,0, 0 };
		res.halfSize[0] = 0.5f * (maxX - minX);
		res.halfSize[1] = 0.5f * (maxY - minY);
		res.position[0] = minX + res.halfSize[0];
		res.position[1] = minY + res.halfSize[1];
		return res;
	}
};


void render(auto& window, const Box& box, int color) {
	std::vector<mikroplot::vec2> vertices;
	for (const auto& vert : box.getVertices()) {
		vertices.push_back({vert[0], vert[1]});
	}
	vertices.push_back(vertices[0]); // Sulje luuppi


	window.drawLines(vertices, color);
}

bool isSphereSphereCollision(const auto& p1, float r1, const auto& p2, float r2) {
	auto d = game_math::sub(p2,p1);
	auto r = r1 + r2;
	return game_math::dot<float>(d, d) < (r * r);
}

bool isAABBCollision(const auto& box1, const auto& box2) {
	auto d = game_math::sub(box1.position, box2.position);
	d[0] = std::abs(d[0]);	
	d[1] = std::abs(d[1]);
	bool collidesX = d[0] < (box1.halfSize[0] + box2.halfSize[0]);
	bool collidesY = d[1] < (box1.halfSize[1] + box2.halfSize[1]);
	return collidesX && collidesY;
}


// Mikropolot: https://github.com/Miceroy/mikroplot
int main() {
	auto body = std::make_shared<Box>();
	body->position = { 0, 0, 0 }; // Huom! 3D, z==0!
	body->halfSize = { 1.5f, 2.5f };
	body->angle = 0.0f; // 1 rad = ~60 astetta

	auto tire1 = std::make_shared<Box>();
	tire1->position = { -1.5, 1.75, 0 };
	tire1->halfSize = { 0.25f, 0.5f };
	tire1->angle = 0.0f;
	tire1->m_parentBox = body;

	auto tire2 = std::make_shared<Box>();
	tire2->position = { 1.5, 1.75, 0 };
	tire2->halfSize = { 0.25f, 0.5f };
	tire2->angle = 0.0f;
	tire2->m_parentBox = body;

	auto tire3 = std::make_shared<Box>();
	tire3->position = { -1.5, -1.75, 0 };
	tire3->halfSize = { 0.25f, 0.5f };
	tire3->angle = 0.0f;
	tire3->m_parentBox = body;

	auto tire4 = std::make_shared<Box>();
	tire4->position = { 1.5, -1.75, 0 };
	tire4->halfSize = { 0.25f, 0.5f };
	tire4->angle = 0.0f;
	tire4->m_parentBox = body;

	auto body2 = std::make_shared<Box>();
	body2->position = { -3, -1, 0 }; // Huom! 3D, z==0!
	body2->halfSize = { 1.0f, 2.0f };
	body2->angle = 0.0f; // 1 rad = ~60 astetta

	mikroplot::Window window(800, 800, "AABB test");
	while (false == window.shouldClose()) {
		float dAngle = window.getKeyState(mikroplot::KEY_1) - window.getKeyState(mikroplot::KEY_2);
		body->angle += dAngle * 0.01f;

		float dx = window.getKeyState(mikroplot::KEY_RIGHT) - window.getKeyState(mikroplot::KEY_LEFT);
		float dy = window.getKeyState(mikroplot::KEY_UP) - window.getKeyState(mikroplot::KEY_DOWN);
		body->position[0] += dx * 0.1f;
		body->position[1] += dy * 0.1f;

		window.setScreen(-10, 10, -10, 10);
		window.drawAxis();

		int color = 11;
#if 0
		if (isSphereSphereCollision(body->position, 1.5f, body2->position, 0.5)) {
			color = 12;
		}
#else
		if (isAABBCollision(body->getAABB(), body2->getAABB())) {
			color = 13;
		}
#endif


#if 1
		// Piirrä auto ja renkaat:
		render(window, *body,  color);
		render(window, *tire1, color);
		render(window, *tire2, color);
		render(window, *tire3, color);
		render(window, *tire4, color);
		// Toinen body
		render(window, *body2, color);
#else 
		window.drawCircle({ body->position[0],body->position[1]}, 1.5f, color);
		window.drawCircle({ body2->position[0],body2->position[1] }, 0.5f, color);
#endif
		window.update();
	}
	return 0;
}