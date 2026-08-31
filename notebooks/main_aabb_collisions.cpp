#include <stdio.h>
#include <mikroplot/window.h>
#include <glm/glm.hpp>
#include <vector>
#include <tuple>
#include <glm/gtc/matrix_transform.hpp> // glm::rotate

glm::vec2 rotatePoint(float angle, const glm::vec2& point) {
	auto matRot = glm::rotate(glm::mat4(1.0), angle, glm::vec3(0, 0, 1));
	auto pointRotated = matRot * glm::vec4(point.x, point.y, 0.0f, 1.0f);
	return glm::vec2(pointRotated.x, pointRotated.y);
}



struct Sphere {
	glm::vec2 position;
	float radius;
	float angle = 0.0f;
	bool collides = false;
	glm::vec2 velocity; // Nopeus


	void render(auto& window) const {
		if (collides) {
			window.drawCircle({ position.x, position.y }, radius, 8);
		}
		else {
			window.drawCircle({ position.x, position.y }, radius);
		}
		auto p1 = rotatePoint(angle, glm::vec2(radius, 0)) + position;
		auto p0 = rotatePoint(angle, glm::vec2(-radius, 0)) + position;
		window.drawLines({ { p1.x,p1.y }, {p0.x, p0.y} }, 11);
	}
};

// Axis-aligned-Bounding-Box
struct AABB {
	glm::vec2 position;
	glm::vec2 halfSize;
	bool collides = false;

	glm::vec2 getSize() const {
		return 2.0f * halfSize;
	}

	auto getVertices() const {
		std::vector<mikroplot::vec2> res; // Huom mikroplot vec2, jotta voidaan renderöidä suoraan viivoina.
		res.push_back({position.x + halfSize.x, position.y + halfSize.y}); // oikea ylä
		res.push_back({ position.x - halfSize.x, position.y + halfSize.y }); // vasen ylä
		res.push_back({ position.x - halfSize.x, position.y - halfSize.y }); // vasen ala
		res.push_back({ position.x + halfSize.x, position.y - halfSize.y }); // oikea ala
		res.push_back({ position.x + halfSize.x, position.y + halfSize.y }); // oikea ylä (sulkee loopin)
		return res;
	}


	void render(auto& window) const {
		auto vertices = getVertices();
		if (collides) {
			window.drawLines(vertices, 8);
		} else {
			window.drawLines(vertices);
		}
	}
};

// Kontaktipiste:
typedef std::tuple<bool, glm::vec2, glm::vec2> ContactManifold;

// Sphere - Sphere
auto hasCollision(const Sphere& objA, const Sphere& objB) {
	auto vecD = objB.position - objA.position;
	float d = glm::length(vecD);
	float totalR = objA.radius + objB.radius;
	bool collides = d < totalR;
	if (collides) {
		glm::vec2 collisionPointInA = objA.position + objA.radius*glm::normalize(vecD);
		glm::vec2 collisionNormalInA = glm::normalize(-vecD); // Törmäyksen normaalivektori.
		return std::make_tuple(true, collisionPointInA, collisionNormalInA); // Törmäys, palauta kontaktipiste ja normaali
	}
	return std::make_tuple(false, glm::vec2(0), glm::vec2(0)); // Ei törmäystä
}

// Optimoitu versio, joka ei käytä neliöjuurta:
bool hasCollisionOptim(const Sphere& objA, const Sphere& objB) {
	auto vecD = objA.position - objB.position;
	float dPow2 = dot(vecD, vecD);
	float totalR = objA.radius + objB.radius;
	return dPow2 < totalR*totalR;
}


bool hasCollision(const AABB& objA, const AABB& objB) {
	float dPosX = std::abs(objB.position.x - objA.position.x); // Abs, koska dPosX pitää olla positiivinen
	float halfSizeSumX = objA.halfSize.x + objB.halfSize.x; // halfSizeSumX > 0, koska halfSize pitää olla > 0
	// Copy-paste ja vaihda x -> y
	float dPosY = std::abs(objB.position.y - objA.position.y); 
	float halfSizeSumY = objA.halfSize.y + objB.halfSize.y;

	return dPosX < halfSizeSumX && dPosY < halfSizeSumY;

}

// ++i
/*operator ++(int& value) {
	value = value + 1;
	return value;
}

// i++
int foo(int& value) {
	int oldValue = value;
	value = value + 1;
	return oldValue;
}
*/

glm::vec2 reflect(const glm::vec2& r, const glm::vec2& N) {
	return r - 2.0f * dot(r, N) * N;
}

// Mikropolot: https://github.com/Miceroy/mikroplot
int main() {
	std::vector<Sphere> spheres;
	std::vector<AABB> aabbs;
#if 1
	spheres.push_back(Sphere{ glm::vec2(0,0),  0.7f});
	spheres.push_back(Sphere{ glm::vec2(3,0), 1.0f });
	spheres.push_back(Sphere{ glm::vec2(-3,3), 1.5f });
#else
	aabbs.push_back(AABB{ glm::vec2(0,0),  glm::vec2(0.5f, 0.5f)  });
	aabbs.push_back(AABB{ glm::vec2(3,0),  glm::vec2(0.75f, 0.5f) });
	aabbs.push_back(AABB{ glm::vec2(-3,3), glm::vec2(1.5f, 1.0f) });
#endif

	// Alkunopeus objektille indeksissä 1
	spheres[1].velocity.x = -0.8f;
	spheres[1].velocity.y = 0.3f;
	spheres[1].velocity *= 5.0f;

	// Alkunopeus objektille indeksissä 2
	spheres[2].velocity.x = 1.0f;
	spheres[2].velocity.y = -1.0f;
	spheres[2].velocity *= 2.0f;

	mikroplot::Window window(800, 800, "AABB collisions");
	mikroplot::Timer timer;
	while (false == window.shouldClose()) {
		int left = window.getKeyState(mikroplot::KeyCodes::KEY_LEFT);
		int right = window.getKeyState(mikroplot::KeyCodes::KEY_RIGHT);
		int up = window.getKeyState(mikroplot::KeyCodes::KEY_UP);
		int down = window.getKeyState(mikroplot::KeyCodes::KEY_DOWN);
		
		// Read input:
		float dx = right - left; // dx kasvaa "oikealle"
		float dy = up - down;  // dy kasvaa ylös

		float deltaTime = timer.getDeltaTime();


		// Integroi (Euler):
		//aabbs[0].position.x += dx * deltaTime;
		//aabbs[0].position.y += dy * deltaTime;

		// Nollaa törmäyslippu objekteilta:
		for (size_t i = 0; i < aabbs.size(); ++i) {
			aabbs[i].collides = false;
		}

		// Tarkista törmäykset:
		for (size_t i = 0; i < aabbs.size(); ++i) {
			const auto& objA = aabbs[i];
			// alussa j = i+1, koska aloitetaan vertaaminen 
			// seuraavasta objeksta alkaen. Tärmäystarkistus 
			// on siis "yksipuolinen", joka nojaa oletukseen
			// että hasCollision(objA, objB) === hasCollision(objB, objA) 
			for (size_t j = i + 1; j < aabbs.size(); ++j) {
				const auto& objB = aabbs[j];

				// Vertaa collision:
				bool collides = hasCollision(objA, objB);

				if (collides) {
					aabbs[i].collides = true;
					aabbs[j].collides = true;
				}
			}
		} // End - Tarkista törmäykset

#if 1
		// Integroi (Euler) objektin 0 liike näppäimen painallukien mukaan:
		spheres[0].position.x += dx * deltaTime;
		spheres[0].position.y += dy * deltaTime;

		// Integroi kaikkien objektien uusi paikka nopeudesta eulerin integraatiolla:
		for (auto& obj : spheres) {
			obj.position += obj.velocity * deltaTime;
		}


		// Nollaa törmäyslippu objekteilta:
		for (size_t i = 0; i < spheres.size(); ++i) {
			spheres[i].collides = false;
		}

		// Tarkista törmäykset:
		for (size_t i = 0; i < spheres.size(); ++i) {
			const auto& objA = spheres[i];


			// Testaa törmäykset reunoihin:
			if (objA.position.x < -10.0 || objA.position.x > 10.0) {
				spheres[i].velocity.x *= -1.0f;
			}
			if (objA.position.y < -10.0 || objA.position.y > 10.0) {
				spheres[i].velocity.y *= -1.0f;
			}

			// alussa j = i+1, koska aloitetaan vertaaminen 
			// seuraavasta objeksta alkaen. Tärmäystarkistus 
			// on siis "yksipuolinen", joka nojaa oletukseen
			// että hasCollision(objA, objB) === hasCollision(objB, objA) 
			for (size_t j = i+1; j < spheres.size(); ++j) {
				const auto& objB = spheres[j];
				//if (i == j) continue;
				// Vertaa collision:
				
				ContactManifold manifold = hasCollision(objA, objB);

				// Unpack tuple:
				const auto& [collides, contactPoint, contactNormal] = manifold;

				if(collides) {
					printf("PosAX: %2.2f, PosAY: %2.2f, CAX: %2.2f, CAY: %2.2f, NAX: %2.2f, NAY: %2.2f\n",
						objA.position.x, objA.position.y, contactPoint.x, contactPoint.y,
						contactNormal.x, contactNormal.y);
					spheres[i].collides = true;
					spheres[j].collides = true;
					// Visualisoi törmäyksen normaali kontaktipisteeseen.
					window.drawLines({ 
						{contactPoint.x, contactPoint.y},
						{contactPoint.x+ 0.5f * contactNormal.x, contactPoint.y + 0.5f * contactNormal.y} });

					// Laske uusi velocity peiliheijastuksella objektille A (indeksi i)
					spheres[i].velocity = 0.9f * reflect(objA.velocity, contactNormal);

					// Laske uusi velocity peiliheijastuksella objektille B (indeksi j)
					spheres[j].velocity = 0.9f * reflect(objB.velocity, -contactNormal);
				}
			}
		}
#endif

		// Render:
		window.setScreen(-10, 10, -10, 10);
		window.drawAxis();
		
		// Render spheres:
		for (const auto& sphere : spheres) {
			sphere.render(window);
		}

		// Render aabbs:
		for (const auto& aabb : aabbs) {
			aabb.render(window);
		}

		window.update();
	}
	return 0;
}